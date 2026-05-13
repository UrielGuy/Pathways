"""
Multicolor SCS0009 servo disc.

Builds a flat disc that mounts to the splined output of an SCS0009 servo
and exports two STL files for multi-material / multi-color printing:

    stl/disc_base.stl  - main body + back stub with servo spline hole
    stl/disc_arcs.stl  - colored top layer: two thin arc bands of radius
                         DISC_RADIUS, centered at (0, DISC_RADIUS) and
                         (DISC_RADIUS, 0), clipped to the disc face

The two STLs share the same coordinate origin, so loading both into a slicer
and assigning different filaments / extruders produces an aligned two-color part.

Recommended print orientation: stub down (touching the build plate). The
disc face prints last so AMS/MMU color changes land on the top surface.
A small support / brim under the disc overhang may help.

Setup:
    pip install -r requirements.txt

Run:
    python spinner_disc.py            # writes STLs + opens ocp_vscode viewer
"""

from __future__ import annotations

import math
import os

from build123d import (
    Axis,
    BuildLine,
    BuildPart,
    BuildSketch,
    CenterArc,
    Circle,
    Line,
    Locations,
    Mode,
    Plane,
    Polyline,
    add,
    export_stl,
    extrude,
    make_face,
    mirror,
)
from ocp_vscode import show, show_object, reset_show, set_port, set_defaults, get_defaults
set_port(3939)


# --- Parameters --------------------------------------------------------------

DISC_RADIUS = 50.0        # mm - configurable
DISC_THICKNESS = 1.0       # mm
ARC_THICKNESS = 0.6        # mm - colored layer height (3 layers at 0.2mm)
ARC_WIDTH = 2.0            # mm - band width of each colored arc

# SCS0009 servo output spline (approximate; tune for printer tolerance)
# Interference fit — no screw; press onto the servo boss.
SPLINE_TEETH = 20
SPLINE_OUTER_D = 3.96      # mm, tip-to-tip across spline teeth
SPLINE_ROOT_D = 3.85       # mm, root-to-root
SPLINE_DEPTH = 3.2         # mm, how far the servo shaft enters

# Back stub that wraps the splined boss
STUB_OUTER_D = 8.0
STUB_HEIGHT = 3.2

OUTPUT_DIR = "stl"

# Derived z-coordinates (stub sits on z=0, disc on top of stub)
_DISC_BOTTOM_Z = STUB_HEIGHT
_DISC_TOP_Z = STUB_HEIGHT + DISC_THICKNESS


# --- Geometry helpers --------------------------------------------------------

def _spline_points(teeth: int, outer_d: float, root_d: float):
    """Zigzag polygon approximating a splined shaft cross-section."""
    pts = []
    total = teeth * 2
    for i in range(total):
        angle = 2.0 * math.pi * i / total
        r = (outer_d if i % 2 == 0 else root_d) * 0.5
        pts.append((r * math.cos(angle), r * math.sin(angle)))
    pts.append(pts[0])  # close
    return pts


# --- Parts -------------------------------------------------------------------

def build_base():
    """Base color: disc body + back stub with spline + screw hole."""
    spline_pts = _spline_points(SPLINE_TEETH, SPLINE_OUTER_D, SPLINE_ROOT_D)

    with BuildPart() as part:
        # Back stub (z = 0 .. STUB_HEIGHT)
        with BuildSketch(Plane.XY):
            Circle(STUB_OUTER_D / 2)
        extrude(amount=STUB_HEIGHT)

        # Disc body on top of stub
        with BuildSketch(Plane.XY.offset(_DISC_BOTTOM_Z)):
            Circle(DISC_RADIUS)
        extrude(amount=DISC_THICKNESS)

        # Splined hole - cut from the bottom (servo side) upward.
        # No screw hole: this is an interference fit onto the servo boss.
        with BuildSketch(Plane.XY):
            with BuildLine():
                Polyline(*spline_pts)
            make_face()
        extrude(amount=SPLINE_DEPTH, mode=Mode.SUBTRACT)

    return part.part


def build_arcs():
    """Second color: tennis-ball-seam pattern.

    Two arc bands of radius DISC_RADIUS centered at the diagonal corners
    (-R, -R) and (R, R). Each arc-circle is tangent to two perpendicular
    cardinal rim points of the disc:

        - center (-R, -R): arc runs from (-R, 0) round through the lower-left
          quadrant to (0, -R)
        - center (+R, +R): arc runs from (+R, 0) round through the upper-right
          quadrant to (0, +R)

    Annular ring intersected with the disc keeps exactly the in-disc quarter.
    """
    r = DISC_RADIUS
    w = ARC_WIDTH
    outer = r + w / 2.0
    inner = r - w / 2.0

    with BuildPart() as part:
        with BuildSketch(Plane.XY.offset(_DISC_TOP_Z)):
            # Arc 1: centered at (-R, -R)
            with Locations((-r, -r)):
                Circle(outer)
                Circle(inner, mode=Mode.SUBTRACT)
            # Arc 2: centered at (+R, +R)
            with Locations((r, r)):
                Circle(outer)
                Circle(inner, mode=Mode.SUBTRACT)
            # Clip to the disc face (drops the parts of each annulus that
            # lie outside the disc, leaving just the two quarter-arc strips)
            Circle(r, mode=Mode.INTERSECT)
        # Extrude *downward* from the disc face so the inlay sits flush with
        # the face. The disc base will subtract this same volume.
        extrude(amount=-ARC_THICKNESS)
    return part.part


# --- Main --------------------------------------------------------------------

def main():
    os.makedirs(OUTPUT_DIR, exist_ok=True)

    arcs = build_arcs()
    # Pocket the disc face so the inlay sits flush — base = disc minus arc volume.
    base = build_base() - arcs

    # Mirror across the XY plane before saving — disc face down on the build
    # plate, stub pointing up. The viewer shows the mirrored geometry too.
    base_out = mirror(base, about=Plane.XY)
    arcs_out = mirror(arcs, about=Plane.XY)

    base_path = os.path.join(OUTPUT_DIR, "disc_base.stl")
    arcs_path = os.path.join(OUTPUT_DIR, "disc_arcs.stl")

    export_stl(base_out, base_path)
    export_stl(arcs_out, arcs_path)
    print(f"wrote {base_path}")
    print(f"wrote {arcs_path}")

    try:
        show(base_out, arcs_out, names=["base", "arcs"])
    except Exception as exc:
        print(f"(ocp_vscode viewer not reachable: {exc})")

if __name__ == "__main__":
    main()
