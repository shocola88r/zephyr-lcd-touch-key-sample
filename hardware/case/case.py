# SPDX-License-Identifier: Apache-2.0
"""Simple 3D-printable case for the Waveshare ESP32-S3-Touch-LCD-2.8.

A one-piece tray: the board's four M2.5 SMT standoffs sit on the floor and
are fastened from below with M2.5 x 4 mm screws (5 mm reaches the PCB).
The wall surrounds the touch glass and ends flush with its front face. Openings keep the USB-C
port usable (power / flashing) with a normal cable, plus the UART / I2C
connectors, the BOOT / RESET / PWR buttons, the TF card slot and the
volume trimmer.

Coordinates follow Waveshare's 3D model (esp32-s3-touch-lcd-2_8.stp),
measured with OpenCascade: X across the short side, Y along the long side
(USB-C at -Y), Z towards the viewer (glass front face at Z = +0.70).

Typical usage:

    mise run case

This writes case.stl and case.step next to this file.
"""

from pathlib import Path

import cadquery as cq

# ---------------------------------------------------------------- parameters
CLEARANCE = 0.30  # gap between glass and wall (per side)
WALL = 2.0
FLOOR = 2.4
CORNER_R = 2.0  # glass corner radius (4 x R2.00 in the drawing)
WITH_SIDE_CONNECTORS = True  # openings for the UART / I2C 4-pin connectors
WITH_VOLUME_HOLE = True  # hole in the floor above the volume trimmer

# ------------------------------------------------- board geometry (from STEP)
GLASS_X = (-25.27, 25.27)
GLASS_Y = (-39.53, 33.53)
GLASS_TOP_Z = 0.70
BACK_Z = -9.33  # bottom of the M2.5 standoffs = deepest point of the board

STANDOFFS = [(-20.5, 27.10), (20.5, 27.10), (-20.5, -32.90), (20.5, -32.90)]
SCREW_HOLE_D = 2.9
SCREW_HEAD_D = 5.2
SCREW_HEAD_DEPTH = 1.4

# USB-C receptacle: x -4.85..4.73, mouth at y -38.28, shell z -8.25..-4.69
USB_X, USB_Z = -0.06, -6.47
USB_W, USB_H = 12.4, 7.0  # big enough for a typical USB-C plug overmold

# 4-pin 1.0 mm connectors next to the USB-C (UART at +X, I2C at -X)
SIDE_CONN_X = (11.5, -11.5)
SIDE_CONN_Z = -6.80
SIDE_CONN_W, SIDE_CONN_H = 7.6, 4.4

# Side buttons on the +X edge (BOOT, RESET, PWR), centre Z -6.0
BUTTON_Y = (19.26, 11.44, 3.62)
BUTTON_Z = -6.0
BUTTON_HOLE_D = 3.4

# TF card slot on the +X edge: y -12.91..-1.56, z -6.62..-5.30
TF_Y, TF_Z = -7.24, -5.96
TF_W, TF_H = 12.6, 3.2

# Volume trimmer on the back: x -22.02..-18.59, y 4.59..7.86
VOLUME_XY = (-20.30, 6.22)
VOLUME_HOLE_D = 4.5

# ---------------------------------------------------------------- derived
cx = (GLASS_X[0] + GLASS_X[1]) / 2
cy = (GLASS_Y[0] + GLASS_Y[1]) / 2
in_w = GLASS_X[1] - GLASS_X[0] + 2 * CLEARANCE
in_l = GLASS_Y[1] - GLASS_Y[0] + 2 * CLEARANCE
out_w = in_w + 2 * WALL
out_l = in_l + 2 * WALL
bottom_z = BACK_Z - FLOOR
height = GLASS_TOP_Z - bottom_z
inner_x = in_w / 2  # inner wall position relative to centre
inner_y_min = GLASS_Y[0] - CLEARANCE


def rounded_box(w, l, h, r, z0):
    """Builds a box centered on the glass, with rounded vertical edges.

    Args:
        w: Width along X in mm.
        l: Length along Y in mm.
        h: Height along Z in mm.
        r: Radius of the vertical edges in mm.
        z0: Z of the bottom face in mm.

    Returns:
        A cq.Workplane holding the box.
    """
    return (
        cq.Workplane("XY", origin=(cx, cy, z0))
        .rect(w, l)
        .extrude(h)
        .edges("|Z")
        .fillet(r)
    )


def wall_slot_y(x, z, w, h, r):
    """Builds a rounded opening through the -Y wall (USB side).

    Args:
        x: X of the opening center in mm.
        z: Z of the opening center in mm.
        w: Width along X in mm.
        h: Height along Z in mm.
        r: Corner radius in mm.

    Returns:
        A cq.Workplane holding the solid to cut away.
    """
    depth = WALL + CLEARANCE + 4
    y_mid = inner_y_min - WALL / 2
    return (
        cq.Workplane("XZ", origin=(x, y_mid, z))
        .rect(w, h)
        .extrude(depth / 2, both=True)
        .edges("|Y")
        .fillet(r)
    )


def wall_slot_x(y, z, w, h, r):
    """Builds a rounded opening through the +X wall (buttons / TF card side).

    Args:
        y: Y of the opening center in mm.
        z: Z of the opening center in mm.
        w: Width along Y in mm.
        h: Height along Z in mm.
        r: Corner radius in mm.

    Returns:
        A cq.Workplane holding the solid to cut away.
    """
    depth = WALL + CLEARANCE + 4
    x_mid = cx + inner_x + WALL / 2
    return (
        cq.Workplane("YZ", origin=(x_mid, y, z))
        .rect(w, h)
        .extrude(depth / 2, both=True)
        .edges("|X")
        .fillet(r)
    )


def build():
    """Builds the case from the parameters at the top of this file.

    Returns:
        A cq.Workplane holding the finished case solid.
    """
    case = rounded_box(out_w, out_l, height, CORNER_R + CLEARANCE + WALL, bottom_z)
    cavity = rounded_box(in_w, in_l, height, CORNER_R + CLEARANCE, BACK_Z)
    case = case.cut(cavity)

    # Screw holes with counterbores from below
    for x, y in STANDOFFS:
        hole = cq.Workplane("XY", origin=(x, y, bottom_z - 1)).circle(SCREW_HOLE_D / 2).extrude(FLOOR + 2)
        head = cq.Workplane("XY", origin=(x, y, bottom_z - 1)).circle(SCREW_HEAD_D / 2).extrude(SCREW_HEAD_DEPTH + 1)
        case = case.cut(hole).cut(head)

    # USB-C (the reason this case exists: keep power / flashing available)
    case = case.cut(wall_slot_y(USB_X, USB_Z, USB_W, USB_H, 2.0))

    if WITH_SIDE_CONNECTORS:
        for x in SIDE_CONN_X:
            case = case.cut(wall_slot_y(x, SIDE_CONN_Z, SIDE_CONN_W, SIDE_CONN_H, 0.8))

    # Buttons: round holes to press with a pin / toothpick
    for y in BUTTON_Y:
        x_mid = cx + inner_x + WALL / 2
        hole = (
            cq.Workplane("YZ", origin=(x_mid, y, BUTTON_Z))
            .circle(BUTTON_HOLE_D / 2)
            .extrude((WALL + CLEARANCE + 4) / 2, both=True)
        )
        case = case.cut(hole)

    case = case.cut(wall_slot_x(TF_Y, TF_Z, TF_W, TF_H, 0.8))

    if WITH_VOLUME_HOLE:
        x, y = VOLUME_XY
        hole = cq.Workplane("XY", origin=(x, y, bottom_z - 1)).circle(VOLUME_HOLE_D / 2).extrude(FLOOR + 2)
        case = case.cut(hole)

    return case


if __name__ == "__main__":
    out = Path(__file__).resolve().parent
    case = build()
    cq.exporters.export(case, str(out / "case.stl"), tolerance=0.02, angularTolerance=0.1)
    cq.exporters.export(case, str(out / "case.step"))
    bb = case.val().BoundingBox()
    print(f"case: {bb.xlen:.2f} x {bb.ylen:.2f} x {bb.zlen:.2f} mm -> {out}/case.stl, case.step")
