"""Parametric, guaranteed-watertight STL generator for the ESP32 Solar Tracker Box.

Generates three zero-support FDM 3D-printable STL files:
  1. weather_house_base.stl  - Ventilated electronics box (108x96x55mm internal space)
                               with 0.96" OLED window, USB port, DHT11/MQ135 louvers,
                               PCB corner ledges, mounting tabs, and rear cable U-notch.
  2. weather_house_roof.stl  - Rigid flat 5mm-thick roof deck (124x112mm) so the dual-axis
                               solar tracker can sit directly on top, plus a 28x10mm rear
                               cable drop-through slot and perimeter weather skirt.
                               (Exported upside-down on Z=0 for 0-support flat printing.)
  3. rain_sensor_stand.stl   - 30-degree angled wedge cradle for the 40x54mm red rain sensor
                               (sits on top corner or beside the box; prints flat with 0 supports).

Customize dimensions in the PARAMETERS section below and re-run:
    python generate_enclosure.py
"""

import math
import pathlib
import struct
from collections import Counter

import numpy as np

# =============================================================================
# PARAMETERS (all units in millimeters) - Adjust here if your hardware differs
# =============================================================================
INNER_W = 108.0        # Internal width (X) - fits 70x90 or 80x90mm perfboards + wires
INNER_D = 96.0         # Internal depth (Y)
WALL = 3.0             # Base wall thickness
FLOOR = 3.0            # Base floor thickness
BOX_H = 58.0           # Main vertical wall height (55mm inside headroom for jumpers)
COLLAR_H = 4.0         # Stepped top weatherproof lip height
COLLAR_INSET = 1.4     # Outer step inset for roof overlap

PCB_LEDGE_SIZE = 10.0  # Corner PCB support pad footprint
PCB_LEDGE_H = 4.0      # Ledge height above floor for solder pins

# 0.96" SSD1306 OLED cutout on front wall (-Y)
OLED_W = 26.2
OLED_H = 15.0
OLED_Z_BOTTOM = 26.0

# Rear open-top cable U-notch on back wall (+Y)
CABLE_NOTCH_W = 28.0
CABLE_NOTCH_Z_BOTTOM = 42.0

# USB / Power slot on left wall (-X)
USB_W = 16.0
USB_H = 12.0
USB_Y_START = -36.0
USB_Z_BOTTOM = 6.0

# Side mounting ears (closed bolt tabs for M3/M4 screws)
EAR_W = 12.0
EAR_D = 22.0
EAR_H = 4.0
EAR_HOLE_W = 5.0
EAR_HOLE_D = 5.0

# Flat Roof parameters (for mounting the solar tracker directly on top)
ROOF_EAVE_X = 5.0      # Left/Right overhang past base outer wall -> 124mm total width
ROOF_EAVE_Y = 5.0      # Front/Back overhang past base outer wall -> 112mm total depth
ROOF_TOP_THICK = 5.0   # Rigid 5mm flat top plate to support solar tracker weight
ROOF_SKIRT_H = 5.0     # Skirt lip hanging down over base collar
ROOF_CLEARANCE = 0.4   # Radial clearance around base collar
ROOF_SLOT_W = 28.0     # Tracker cable drop-through slot width (X)
ROOF_SLOT_D = 10.0     # Tracker cable drop-through slot depth (Y)
ROOF_SLOT_Y_START = 34.0  # Near rear inside cavity (Y = +34..+44)

# 30-degree angled stand for ~40x54mm red YL-83 rain sensor
STAND_INNER_W = 42.0
STAND_RAIL_W = 3.5
STAND_SLOPE_LEN = 56.0
STAND_ANGLE_DEG = 30.0
STAND_DRAIN_GAP_W = 16.0
# =============================================================================


def build_grid_mesh(xs, ys, zs, is_solid_fn):
    """Build a watertight manifold triangle mesh from an exact non-uniform 3D grid."""
    nx, ny, nz = len(xs) - 1, len(ys) - 1, len(zs) - 1
    solid = np.zeros((nx, ny, nz), dtype=bool)
    for i in range(nx):
        cx = 0.5 * (xs[i] + xs[i + 1])
        for j in range(ny):
            cy = 0.5 * (ys[j] + ys[j + 1])
            for k in range(nz):
                cz = 0.5 * (zs[k] + zs[k + 1])
                solid[i, j, k] = bool(is_solid_fn(cx, cy, cz))

    tris = []

    def cell_filled(i, j, k):
        if 0 <= i < nx and 0 <= j < ny and 0 <= k < nz:
            return solid[i, j, k]
        return False

    def add_quad(p0, p1, p2, p3):
        tris.append((p0, p1, p2))
        tris.append((p0, p2, p3))

    for i in range(nx):
        x0, x1 = xs[i], xs[i + 1]
        for j in range(ny):
            y0, y1 = ys[j], ys[j + 1]
            for k in range(nz):
                if not solid[i, j, k]:
                    continue
                z0, z1 = zs[k], zs[k + 1]

                if not cell_filled(i - 1, j, k):
                    add_quad((x0, y0, z0), (x0, y0, z1), (x0, y1, z1), (x0, y1, z0))
                if not cell_filled(i + 1, j, k):
                    add_quad((x1, y0, z0), (x1, y1, z0), (x1, y1, z1), (x1, y0, z1))
                if not cell_filled(i, j - 1, k):
                    add_quad((x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1))
                if not cell_filled(i, j + 1, k):
                    add_quad((x0, y1, z0), (x0, y1, z1), (x1, y1, z1), (x1, y1, z0))
                if not cell_filled(i, j, k - 1):
                    add_quad((x0, y0, z0), (x0, y1, z0), (x1, y1, z0), (x1, y0, z0))
                if not cell_filled(i, j, k + 1):
                    add_quad((x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1))

    return tris


def build_base_mesh():
    """Construct the main ventilated enclosure base mesh."""
    hx_in = INNER_W / 2.0
    hy_in = INNER_D / 2.0
    hx_out = hx_in + WALL
    hy_out = hy_in + WALL
    hx_col = hx_out - COLLAR_INSET
    hy_col = hy_out - COLLAR_INSET

    right_vent_centers = [-25.0, -15.0, -5.0, 5.0, 15.0, 25.0]
    right_vent_w = 4.5
    left_vent_centers = [6.0, 16.0, 26.0, 36.0]
    left_vent_w = 4.0

    ear_x_in = hx_out + 0.5 * (EAR_W - EAR_HOLE_W)
    ear_x_out = ear_x_in + EAR_HOLE_W

    xs_set = {
        -hx_out - EAR_W, -ear_x_out, -ear_x_in, -hx_out, -hx_col, -hx_in, -hx_in + PCB_LEDGE_SIZE,
        -CABLE_NOTCH_W / 2.0, -OLED_W / 2.0,
        OLED_W / 2.0, CABLE_NOTCH_W / 2.0,
        hx_in - PCB_LEDGE_SIZE, hx_in, hx_col, hx_out, ear_x_in, ear_x_out, hx_out + EAR_W
    }

    ys_set = {
        -hy_out, -hy_col, -hy_in, -hy_in + PCB_LEDGE_SIZE,
        USB_Y_START, USB_Y_START + USB_W,
        -EAR_D / 2.0, -EAR_HOLE_D / 2.0, EAR_HOLE_D / 2.0, EAR_D / 2.0,
        hy_in - PCB_LEDGE_SIZE, hy_in, hy_col, hy_out
    }
    for c in right_vent_centers:
        ys_set.add(c - right_vent_w / 2.0)
        ys_set.add(c + right_vent_w / 2.0)
    for c in left_vent_centers:
        ys_set.add(c - left_vent_w / 2.0)
        ys_set.add(c + left_vent_w / 2.0)

    zs_set = {
        0.0, FLOOR, EAR_H, USB_Z_BOTTOM, FLOOR + PCB_LEDGE_H,
        14.0, 16.0, USB_Z_BOTTOM + USB_H,
        OLED_Z_BOTTOM, OLED_Z_BOTTOM + OLED_H,
        CABLE_NOTCH_Z_BOTTOM, 46.0, BOX_H, BOX_H + COLLAR_H
    }

    xs = sorted(xs_set)
    ys = sorted(ys_set)
    zs = sorted(zs_set)

    def in_slot(val, centers, width):
        hw = width / 2.0
        return any(c - hw < val < c + hw for c in centers)

    def is_solid(x, y, z):
        if abs(x) > hx_out:
            if z < EAR_H and abs(y) < EAR_D / 2.0:
                if abs(y) < EAR_HOLE_D / 2.0 and ear_x_in < abs(x) < ear_x_out:
                    return False
                return True
            return False

        if z > BOX_H:
            if abs(x) > hx_col or abs(y) > hy_col:
                return False
            if abs(x) < hx_in and abs(y) < hy_in:
                return False
            if y > hy_in and abs(x) < CABLE_NOTCH_W / 2.0 and z > CABLE_NOTCH_Z_BOTTOM:
                return False
            return True

        if z < FLOOR:
            return True

        if z < FLOOR + PCB_LEDGE_H:
            if (abs(x) > hx_in - PCB_LEDGE_SIZE and abs(x) < hx_in and
                    abs(y) > hy_in - PCB_LEDGE_SIZE and abs(y) < hy_in):
                return True

        if abs(x) < hx_in and abs(y) < hy_in:
            return False

        if y < -hy_in and abs(x) < OLED_W / 2.0 and OLED_Z_BOTTOM < z < OLED_Z_BOTTOM + OLED_H:
            return False

        if y > hy_in and abs(x) < CABLE_NOTCH_W / 2.0 and z > CABLE_NOTCH_Z_BOTTOM:
            return False

        if x < -hx_in:
            if USB_Y_START < y < USB_Y_START + USB_W and USB_Z_BOTTOM < z < USB_Z_BOTTOM + USB_H:
                return False
            if in_slot(y, left_vent_centers, left_vent_w) and 16.0 < z < 46.0:
                return False

        if x > hx_in:
            if in_slot(y, right_vent_centers, right_vent_w) and 14.0 < z < 46.0:
                return False

        return True

    return build_grid_mesh(xs, ys, zs, is_solid)


def build_flat_roof_mesh():
    """Construct the flat rigid top roof deck (exported upside-down at Z=0 for 0-support printing)."""
    hx_base_out = INNER_W / 2.0 + WALL
    hy_base_out = INNER_D / 2.0 + WALL
    hx_col = hx_base_out - COLLAR_INSET
    hy_col = hy_base_out - COLLAR_INSET

    rx_out = hx_base_out + ROOF_EAVE_X    # 62.0 -> 124mm total width
    ry_out = hy_base_out + ROOF_EAVE_Y    # 56.0 -> 112mm total depth
    rx_in = hx_col + ROOF_CLEARANCE       # 56.0 -> 112mm inner skirt
    ry_in = hy_col + ROOF_CLEARANCE       # 50.0 -> 100mm inner skirt

    xs = sorted({-rx_out, -rx_in, -ROOF_SLOT_W / 2.0, ROOF_SLOT_W / 2.0, rx_in, rx_out})
    ys = sorted({-ry_out, -ry_in, ROOF_SLOT_Y_START, ROOF_SLOT_Y_START + ROOF_SLOT_D, ry_in, ry_out})
    zs = [0.0, ROOF_TOP_THICK, ROOF_TOP_THICK + ROOF_SKIRT_H]

    def is_solid(x, y, z):
        # Z = 0..ROOF_TOP_THICK is the flat rigid top deck (prints flat on bed!)
        if z < ROOF_TOP_THICK:
            if abs(x) < ROOF_SLOT_W / 2.0 and ROOF_SLOT_Y_START < y < ROOF_SLOT_Y_START + ROOF_SLOT_D:
                return False
            return True
        # Z = ROOF_TOP_THICK..+SKIRT_H is the perimeter skirt pointing up during print
        if abs(x) < rx_in and abs(y) < ry_in:
            return False
        return True

    return build_grid_mesh(xs, ys, zs, is_solid)


def build_rain_stand_mesh():
    """Construct a 30-degree tilted wedge stand for the red rain sensor (prints flat on Z=0)."""
    half_in = STAND_INNER_W / 2.0         # 21.0
    half_out = half_in + STAND_RAIL_W     # 24.5
    half_gap = STAND_DRAIN_GAP_W / 2.0    # 8.0

    rad = math.radians(STAND_ANGLE_DEG)
    base_d = STAND_SLOPE_LEN * math.cos(rad) + 6.0  # ~54.5mm
    front_h = 6.0
    back_h = front_h + base_d * math.tan(rad)       # ~37.5mm
    rail_h = 3.5                                    # Vertical rail height above slope
    stop_d = 5.0                                    # Bottom rest stop depth along Y

    xs = sorted({-half_out, -half_in, -half_gap, half_gap, half_in, half_out})
    ys = sorted({0.0, stop_d, base_d - 8.0, base_d})

    nx = len(xs) - 1
    ny = len(ys) - 1

    def z_slope(y):
        return front_h + y * math.tan(rad)

    # Track k = 0: main solid wedge body (0 -> z_slope(y))
    # Track k = 1: side rails / bottom stop ledges (z_slope(y) -> z_slope(y) + rail_h)
    solid = np.zeros((nx, ny, 2), dtype=bool)
    for ix in range(nx):
        xc = 0.5 * (xs[ix] + xs[ix + 1])
        for iy in range(ny):
            yc = 0.5 * (ys[iy] + ys[iy + 1])
            solid[ix, iy, 0] = True
            in_side_rail = half_in < abs(xc) < half_out
            in_bottom_stop = (half_gap < abs(xc) < half_in) and (yc < stop_d)
            if in_side_rail or in_bottom_stop:
                solid[ix, iy, 1] = True

    tris = []

    def add_tri(a, b, c):
        ux, uy, uz = b[0] - a[0], b[1] - a[1], b[2] - a[2]
        vx, vy, vz = c[0] - a[0], c[1] - a[1], c[2] - a[2]
        nx_v = uy * vz - uz * vy
        ny_v = uz * vx - ux * vz
        nz_v = ux * vy - uy * vx
        if nx_v * nx_v + ny_v * ny_v + nz_v * nz_v > 1e-14:
            tris.append((a, b, c))

    def add_quad(p0, p1, p2, p3):
        add_tri(p0, p1, p2)
        add_tri(p0, p2, p3)

    def filled(ix, iy, ik):
        if 0 <= ix < nx and 0 <= iy < ny and 0 <= ik < 2:
            return bool(solid[ix, iy, ik])
        return False

    for ix in range(nx):
        x0, x1 = xs[ix], xs[ix + 1]
        for iy in range(ny):
            y0, y1 = ys[iy], ys[iy + 1]
            zs0, zs1 = z_slope(y0), z_slope(y1)
            for ik in range(2):
                if not solid[ix, iy, ik]:
                    continue
                zb0, zb1 = (0.0, 0.0) if ik == 0 else (zs0, zs1)
                zt0, zt1 = (zs0, zs1) if ik == 0 else (zs0 + rail_h, zs1 + rail_h)

                if not filled(ix - 1, iy, ik):
                    add_quad((x0, y0, zb0), (x0, y0, zt0), (x0, y1, zt1), (x0, y1, zb1))
                if not filled(ix + 1, iy, ik):
                    add_quad((x1, y0, zb0), (x1, y1, zb1), (x1, y1, zt1), (x1, y0, zt0))
                if not filled(ix, iy - 1, ik):
                    add_quad((x0, y0, zb0), (x1, y0, zb0), (x1, y0, zt0), (x0, y0, zt0))
                if not filled(ix, iy + 1, ik):
                    add_quad((x0, y1, zb1), (x0, y1, zt1), (x1, y1, zt1), (x1, y1, zb1))
                if not filled(ix, iy, ik - 1):
                    add_quad((x0, y0, zb0), (x0, y1, zb1), (x1, y1, zb1), (x1, y0, zb0))
                if not filled(ix, iy, ik + 1):
                    add_quad((x0, y0, zt0), (x1, y0, zt0), (x1, y1, zt1), (x0, y1, zt1))

    return tris


def verify_and_write_stl(tris, out_path, name):
    """Verify mesh is watertight 2-manifold with positive volume and write binary STL."""
    edge_counts = Counter()
    zero_area = 0
    signed_vol = 0.0

    for a, b, c in tris:
        ax, ay, az = a
        bx, by, bz = b
        cx, cy, cz = c

        ux, uy, uz = bx - ax, by - ay, bz - az
        vx, vy, vz = cx - ax, cy - ay, cz - az
        nx = uy * vz - uz * vy
        ny = uz * vx - ux * vz
        nz = ux * vy - uy * vx
        area2 = math.sqrt(nx * nx + ny * ny + nz * nz)
        if area2 < 1e-9:
            zero_area += 1

        signed_vol += (
            ax * (by * cz - bz * cy)
            - ay * (bx * cz - bz * cx)
            + az * (bx * cy - by * cx)
        )

        ka = (round(ax, 4), round(ay, 4), round(az, 4))
        kb = (round(bx, 4), round(by, 4), round(bz, 4))
        kc = (round(cx, 4), round(cy, 4), round(cz, 4))
        edge_counts[(ka, kb)] += 1
        edge_counts[(kb, kc)] += 1
        edge_counts[(kc, ka)] += 1

    boundary_edges = 0
    non_manifold = 0
    for (u, v), cnt in edge_counts.items():
        if cnt != 1:
            non_manifold += 1
        if edge_counts.get((v, u), 0) != 1:
            boundary_edges += 1

    vol_cm3 = (signed_vol / 6.0) / 1000.0
    print(f"[{name}] Triangles: {len(tris)}, Volume: {vol_cm3:.2f} cm^3, "
          f"Zero-area: {zero_area}, Boundary edges: {boundary_edges}, Non-manifold: {non_manifold}")

    assert zero_area == 0, f"{name}: found {zero_area} zero-area triangles"
    assert boundary_edges == 0, f"{name}: mesh is not watertight ({boundary_edges} boundary edges)"
    assert non_manifold == 0, f"{name}: mesh is non-manifold ({non_manifold} edges)"
    assert vol_cm3 > 0, f"{name}: negative volume ({vol_cm3}), normals inverted"

    header = f"ESP32 Solar Tracker Enclosure - {name}".encode("ascii")[:80].ljust(80, b"\x00")
    with open(out_path, "wb") as f:
        f.write(header)
        f.write(struct.pack("<I", len(tris)))
        for a, b, c in tris:
            ux, uy, uz = b[0] - a[0], b[1] - a[1], b[2] - a[2]
            vx, vy, vz = c[0] - a[0], c[1] - a[1], c[2] - a[2]
            nx = uy * vz - uz * vy
            ny = uz * vx - ux * vz
            nz = ux * vy - uy * vx
            norm = math.sqrt(nx * nx + ny * ny + nz * nz) or 1.0
            f.write(struct.pack("<12fH",
                                nx / norm, ny / norm, nz / norm,
                                a[0], a[1], a[2],
                                b[0], b[1], b[2],
                                c[0], c[1], c[2],
                                0))
    print(f"  Saved: {out_path} ({out_path.stat().st_size} bytes)")


def main():
    out_dir = pathlib.Path(__file__).resolve().parent
    base_tris = build_base_mesh()
    roof_tris = build_flat_roof_mesh()
    stand_tris = build_rain_stand_mesh()

    verify_and_write_stl(base_tris, out_dir / "weather_house_base.stl", "Base")
    verify_and_write_stl(roof_tris, out_dir / "weather_house_roof.stl", "FlatRoof")
    verify_and_write_stl(stand_tris, out_dir / "rain_sensor_stand.stl", "RainStand")


if __name__ == "__main__":
    main()
