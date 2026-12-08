/*
 * Hynitron CST328 / CST3530 capacitive touch controller (Zephyr input driver)
 *
 * The Waveshare ESP32-S3-Touch-LCD-2.8 uses a CST328 (I2C 0x1A) on V1 boards
 * and a CST3530 (0x58) on V2 boards. After reset the driver probes both
 * addresses and uses the chip that answers. Only the first touch point is
 * reported; rotation is set with the touchscreen-common DT properties.
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#define DT_DRV_COMPAT hynitron_cst3xx

#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/input/input.h>
#include <zephyr/input/input_touch.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(cst3xx, CONFIG_INPUT_LOG_LEVEL);

#define CST328_ADDR             0x1A
#define CST328_REG_POINTS       0xD000 /* point 1: [0] state [1] X high [2] Y high [3] X/Y low nibbles [4] strength */
#define CST328_REG_POINT_NUM    0xD005 /* low nibble = point count; write 0 after reading */
#define CST328_REG_NORMAL_MODE  0xD109
#define CST328_MAX_POINTS       5

#define CST3530_ADDR            0x58
#define CST3530_REG_DATA        0xD0070000 /* 9 bytes: [3] count [4] X low [5] Y low [7] X/Y high nibbles [8] valid flag */
#define CST3530_REG_END_READ    0xD00002AB /* tells the chip the read is finished */
#define CST3530_MAX_POINTS      5

enum cst3xx_chip {
    CHIP_NONE,
    CHIP_CST328,
    CHIP_CST3530,
};

struct cst3xx_config {
    struct input_touchscreen_common_config common; /* must be the first member */
    struct i2c_dt_spec bus;
    struct gpio_dt_spec reset_gpio;
    struct gpio_dt_spec int_gpio;
    uint32_t poll_period_ms;
};

struct cst3xx_data {
    const struct device *dev;
    struct k_work_delayable work;
    struct gpio_callback int_cb;
    enum cst3xx_chip chip;
    uint16_t addr;
    bool pressed;
};

/* ---------- I2C (register addresses are big endian) ---------- */

/**
 * @brief Reads from a register of the detected chip.
 *
 * @param dev      Touch device.
 * @param reg      Register address.
 * @param reg_len  Address length in bytes (2 for CST328, 4 for CST3530).
 * @param[out] buf Receives the data.
 * @param len      Number of bytes to read.
 *
 * @return 0 on success, or a negative errno from the I2C transfer.
 */
static int read_reg(const struct device *dev, uint32_t reg, size_t reg_len, uint8_t *buf, size_t len)
{
    const struct cst3xx_config *cfg = dev->config;
    struct cst3xx_data *data = dev->data;
    uint8_t r[4];

    for (size_t i = 0; i < reg_len; i++) {
        r[i] = (uint8_t)(reg >> (8 * (reg_len - 1 - i)));
    }
    return i2c_write_read(cfg->bus.bus, data->addr, r, reg_len, buf, len);
}

/**
 * @brief Writes to a register of the detected chip.
 *
 * @param dev     Touch device.
 * @param reg     Register address.
 * @param reg_len Address length in bytes (2 for CST328, 4 for CST3530).
 * @param val     Data to write; may be NULL when len is 0.
 * @param len     Number of data bytes.
 *
 * @return 0 on success, -EINVAL if the frame is too long, or a negative errno
 *         from the I2C transfer.
 */
static int write_reg(const struct device *dev, uint32_t reg, size_t reg_len, const uint8_t *val, size_t len)
{
    const struct cst3xx_config *cfg = dev->config;
    struct cst3xx_data *data = dev->data;
    uint8_t b[8];

    if (reg_len + len > sizeof(b)) {
        return -EINVAL;
    }
    for (size_t i = 0; i < reg_len; i++) {
        b[i] = (uint8_t)(reg >> (8 * (reg_len - 1 - i)));
    }
    for (size_t i = 0; i < len; i++) {
        b[reg_len + i] = val[i];
    }
    return i2c_write(cfg->bus.bus, b, reg_len + len, data->addr);
}

/* ---------- Reading coordinates ---------- */

/**
 * @brief Reads the first touch point from a CST328.
 *
 * @param dev          Touch device.
 * @param[out] touched Receives whether a finger is down.
 * @param[out] x       Receives the native X coordinate when touched.
 * @param[out] y       Receives the native Y coordinate when touched.
 *
 * @return 0 on success, or a negative errno.
 */
static int cst328_read(const struct device *dev, bool *touched, uint16_t *x, uint16_t *y)
{
    static const uint8_t zero = 0;
    uint8_t num;
    uint8_t p[5];
    int ret;

    ret = read_reg(dev, CST328_REG_POINT_NUM, 2, &num, 1);
    if (ret < 0) {
        return ret;
    }
    uint8_t cnt = num & 0x0F;
    if (cnt == 0 || cnt > CST328_MAX_POINTS) {
        *touched = false;
        return write_reg(dev, CST328_REG_POINT_NUM, 2, &zero, 1);
    }
    ret = read_reg(dev, CST328_REG_POINTS, 2, p, sizeof(p));
    if (ret < 0) {
        return ret;
    }
    *touched = true;
    *x = (uint16_t)((p[1] << 4) | (p[3] >> 4));
    *y = (uint16_t)((p[2] << 4) | (p[3] & 0x0F));
    return write_reg(dev, CST328_REG_POINT_NUM, 2, &zero, 1);
}

/**
 * @brief Reads the first touch point from a CST3530.
 *
 * @param dev          Touch device.
 * @param[out] touched Receives whether a finger is down.
 * @param[out] x       Receives the native X coordinate when touched.
 * @param[out] y       Receives the native Y coordinate when touched.
 *
 * @return 0 on success, or a negative errno.
 */
static int cst3530_read(const struct device *dev, bool *touched, uint16_t *x, uint16_t *y)
{
    uint8_t b[9];
    int ret;

    ret = read_reg(dev, CST3530_REG_DATA, 4, b, sizeof(b));
    if (ret < 0) {
        return ret;
    }
    uint8_t cnt = b[3] & 0x0F;
    *touched = cnt > 0 && cnt <= CST3530_MAX_POINTS && (b[8] & 0xF0) != 0;
    if (*touched) {
        *x = (uint16_t)(((b[7] & 0x0F) << 8) | b[4]);
        *y = (uint16_t)(((b[7] & 0xF0) << 4) | b[5]);
    }
    return write_reg(dev, CST3530_REG_END_READ, 4, NULL, 0);
}

/**
 * @brief Reads the controller and reports touch events.
 *
 * Runs on the system workqueue, triggered by the interrupt or by polling.
 *
 * @param work The delayable work item embedded in cst3xx_data.
 */
static void cst3xx_work_handler(struct k_work *work)
{
    struct k_work_delayable *dwork = k_work_delayable_from_work(work);
    struct cst3xx_data *data = CONTAINER_OF(dwork, struct cst3xx_data, work);
    const struct device *dev = data->dev;
    const struct cst3xx_config *cfg = dev->config;
    bool touched = false;
    uint16_t x = 0, y = 0;
    int ret;

    if (data->chip == CHIP_CST328) {
        ret = cst328_read(dev, &touched, &x, &y);
    } else {
        ret = cst3530_read(dev, &touched, &x, &y);
    }
    if (ret < 0) {
        LOG_WRN("read failed (%d)", ret);
    } else if (touched) {
        LOG_DBG("touch x=%u y=%u", x, y);
        input_touchscreen_report_pos(dev, x, y, K_FOREVER);
        input_report_key(dev, INPUT_BTN_TOUCH, 1, true, K_FOREVER);
        data->pressed = true;
    } else if (data->pressed) {
        input_report_key(dev, INPUT_BTN_TOUCH, 0, true, K_FOREVER);
        data->pressed = false;
    }

    /*
     * Without an interrupt line, always poll. With one, keep polling while
     * touched so the release is not missed.
     */
    if (cfg->int_gpio.port == NULL || data->pressed) {
        k_work_reschedule(&data->work, K_MSEC(cfg->poll_period_ms));
    }
}

/**
 * @brief Schedules a read when the interrupt line becomes active.
 *
 * @param port GPIO port (unused).
 * @param cb   Callback embedded in cst3xx_data.
 * @param pins Triggered pins (unused).
 */
static void cst3xx_isr(const struct device *port, struct gpio_callback *cb, uint32_t pins)
{
    ARG_UNUSED(port);
    ARG_UNUSED(pins);
    struct cst3xx_data *data = CONTAINER_OF(cb, struct cst3xx_data, int_cb);

    k_work_reschedule(&data->work, K_NO_WAIT);
}

/* ---------- Initialization ---------- */

/**
 * @brief Detects which controller is fitted.
 *
 * Tries CST328 at 0x1A first, then CST3530 at 0x58, and sets data->chip and
 * data->addr to the one that answers.
 *
 * @param dev Touch device.
 *
 * @return 0 if a chip was found, otherwise -ENODEV.
 */
static int cst3xx_detect(const struct device *dev)
{
    struct cst3xx_data *data = dev->data;
    uint8_t buf[9];

    data->addr = CST328_ADDR;
    if (read_reg(dev, CST328_REG_POINT_NUM, 2, buf, 1) == 0) {
        data->chip = CHIP_CST328;
        (void)write_reg(dev, CST328_REG_NORMAL_MODE, 2, NULL, 0);
        LOG_INF("CST328 found at 0x%02x", data->addr);
        return 0;
    }

    data->addr = CST3530_ADDR;
    if (read_reg(dev, CST3530_REG_DATA, 4, buf, sizeof(buf)) == 0) {
        data->chip = CHIP_CST3530;
        (void)write_reg(dev, CST3530_REG_END_READ, 4, NULL, 0);
        LOG_INF("CST3530 found at 0x%02x", data->addr);
        return 0;
    }

    data->chip = CHIP_NONE;
    LOG_ERR("no CST328 (0x%02x) or CST3530 (0x%02x) responded", CST328_ADDR, CST3530_ADDR);
    return -ENODEV;
}

/**
 * @brief Resets the controller, detects the chip and starts interrupts or polling.
 *
 * @param dev Touch device.
 *
 * @return 0 on success, or a negative errno.
 */
static int cst3xx_init(const struct device *dev)
{
    const struct cst3xx_config *cfg = dev->config;
    struct cst3xx_data *data = dev->data;
    int ret;

    data->dev = dev;
    k_work_init_delayable(&data->work, cst3xx_work_handler);

    if (!i2c_is_ready_dt(&cfg->bus)) {
        LOG_ERR("I2C bus not ready");
        return -ENODEV;
    }

    if (cfg->reset_gpio.port != NULL) {
        if (!gpio_is_ready_dt(&cfg->reset_gpio)) {
            return -ENODEV;
        }
        /* Assert reset (logical 1), release it, then wait for either chip to boot */
        ret = gpio_pin_configure_dt(&cfg->reset_gpio, GPIO_OUTPUT_ACTIVE);
        if (ret < 0) {
            return ret;
        }
        k_msleep(20);
        gpio_pin_set_dt(&cfg->reset_gpio, 0);
        k_msleep(300);
    }

    ret = cst3xx_detect(dev);
    if (ret < 0) {
        return ret;
    }

    if (cfg->int_gpio.port != NULL) {
        if (!gpio_is_ready_dt(&cfg->int_gpio)) {
            return -ENODEV;
        }
        ret = gpio_pin_configure_dt(&cfg->int_gpio, GPIO_INPUT);
        if (ret < 0) {
            return ret;
        }
        gpio_init_callback(&data->int_cb, cst3xx_isr, BIT(cfg->int_gpio.pin));
        ret = gpio_add_callback_dt(&cfg->int_gpio, &data->int_cb);
        if (ret < 0) {
            return ret;
        }
        ret = gpio_pin_interrupt_configure_dt(&cfg->int_gpio, GPIO_INT_EDGE_TO_ACTIVE);
        if (ret < 0) {
            return ret;
        }
    } else {
        k_work_reschedule(&data->work, K_MSEC(cfg->poll_period_ms));
    }
    return 0;
}

#define CST3XX_DEFINE(inst)                                                                        \
    static const struct cst3xx_config cst3xx_config_##inst = {                                     \
        .common = INPUT_TOUCH_DT_INST_COMMON_CONFIG_INIT(inst),                                    \
        .bus = I2C_DT_SPEC_INST_GET(inst),                                                         \
        .reset_gpio = GPIO_DT_SPEC_INST_GET_OR(inst, reset_gpios, {0}),                            \
        .int_gpio = GPIO_DT_SPEC_INST_GET_OR(inst, irq_gpios, {0}),                                \
        .poll_period_ms = DT_INST_PROP(inst, poll_period_ms),                                      \
    };                                                                                             \
    static struct cst3xx_data cst3xx_data_##inst;                                                  \
    DEVICE_DT_INST_DEFINE(inst, cst3xx_init, NULL, &cst3xx_data_##inst, &cst3xx_config_##inst,     \
                          POST_KERNEL, CONFIG_INPUT_INIT_PRIORITY, NULL);

INPUT_TOUCH_STRUCT_CHECK(struct cst3xx_config);

DT_INST_FOREACH_STATUS_OKAY(CST3XX_DEFINE)
