
from build123d import *
from ocp_vscode import show, show_object, reset_show, set_port, set_defaults, get_defaults
from math import ceil, atan2, pi

set_port(3939)

WIDTH = 8
HEIGHT = 12
DIAMETER = 100
TOLERANCE = 0.5

OUT_OFFSET = 65
IN_OFFSET = 50

SCREW_R = 3.6
SCREWS_DIST = 107


with BuildSketch(mode=Mode.SUBTRACT) as keyhole: 
    Circle(6.05)
    with Locations((0, 9 - (18-15.21))):
        Circle(3.1)
    make_hull();


with BuildSketch() as panel_back:
    with GridLocations((DIAMETER + TOLERANCE), (DIAMETER + TOLERANCE), WIDTH, HEIGHT):
        Circle(DIAMETER /2 + TOLERANCE / 2 + OUT_OFFSET)
    offset(amount = -IN_OFFSET, kind=Kind.ARC)

    with GridLocations(WIDTH * (DIAMETER + TOLERANCE) - 10, (DIAMETER + TOLERANCE), 2, HEIGHT - 1):
        Circle(SCREW_R, mode=Mode.SUBTRACT)


    with GridLocations((DIAMETER + TOLERANCE), HEIGHT * (DIAMETER + TOLERANCE) - 10, WIDTH - 1, 2):
        Circle(SCREW_R, mode=Mode.SUBTRACT)

    with GridLocations(WIDTH * (DIAMETER + TOLERANCE) - 20, HEIGHT * (DIAMETER + TOLERANCE) - 20, 2, 2):
        Circle(SCREW_R, mode=Mode.SUBTRACT)



with BuildSketch() as panel_front:
    add(panel_back.sketch)
    with GridLocations((DIAMETER + TOLERANCE), (DIAMETER + TOLERANCE), WIDTH, HEIGHT):
        add(keyhole, mode=Mode.SUBTRACT)
        with Locations([(0, -8), (0, 5.7 + 14.25)]):
            Circle(1.6/2, mode=Mode.SUBTRACT)

show(panel_front)

for name, sk in [("panel_front", panel_front), ("panel_back", panel_back)]:
    exporter = ExportDXF(unit=Unit.MM)
    exporter.add_shape(sk.sketch)
    exporter.write(f"{name}.dxf")