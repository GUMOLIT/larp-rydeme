"""Drawings and rows that several pages share."""

from kit import *

MARGIN = 40
INNER = WIDTH - 2 * MARGIN

MAP_HEIGHT = 560
ROAD_DOTS, STREET_DOTS, BUSY_AREAS = 60, 160, 4


def live_map():
    """One map for all pages that show one. The plugin draws the roads with dots and moves the pins."""

    def pin(name, color, middle):
        return placed(name, 60, 60, node("Children", rect(0, 0, 60, 60, color, 30, edge=(NIGHT, 5)), rect(20, 20, 20, 20, NIGHT, middle)))

    def busy_area(name):
        return placed(name, 110, 110, node("Children", rect(0, 0, 110, 110, PINK, 55, alpha=30), picture(28, 28, 54, "APP_ICON_TAXI")))

    driver = [rect(0, 0, 88, 88, PINK, 44, alpha=30), picture(12, 12, 64, "BLIP_TAXI")]
    return panel(
        0, 0, WIDTH, MAP_HEIGHT,
        rect(0, 0, WIDTH, MAP_HEIGHT, CARD),
        canvas(
            WIDTH, MAP_HEIGHT,
            *(placed_dot(f"street_{i}", 24, STREET) for i in range(STREET_DOTS)),
            *(placed_dot(f"to_pickup_{i}", 16, WHITE) for i in range(ROAD_DOTS)),
            *(placed_dot(f"to_dropoff_{i}", 16, PINK) for i in range(ROAD_DOTS)),
            *(busy_area(f"area_{i}") for i in range(BUSY_AREAS)),
            pin("dropoff", PINK, 0),
            pin("pickup", WHITE, 10),
            placed("driver", 88, 88, node("Children", *driver)),
        ),
        visible=shown_if("map"),
        name="PAN_RydeMe_Map",
    )


def sheet(top):
    """The sheet over a map's lower part: round at the top, and square down to the edge of the page."""
    corner = 48
    return [
        rect(0, top, WIDTH, 3 * corner, NIGHT, corner),
        rect(0, top + corner, WIDTH, HEIGHT - top - corner, NIGHT),
    ]


BAR_HEIGHT = 128


def bar(title=None, slot=None):
    """The bar at the top of the app's own pages, measured as theirs."""
    return [
        rect(0, 0, WIDTH, BAR_HEIGHT - 2, PINK),
        picture(32, 40, 48, "APP_NAVIGATION_BAR_BACK", style=BAR_ARROW),
        text(96, 34, WIDTH - 96 - 48, title, slot=slot, size=48, style=BAR_TEXT, color=NIGHT),
        styled(0, BAR_HEIGHT - 2, WIDTH, 2, BAR_LINE),
    ]


def paper(title=None, slot=None):
    return [rect(0, 0, WIDTH, HEIGHT, NIGHT), *bar(title, slot)]


def card(y, height):
    return rect(MARGIN, y, INNER, height, CARD, 16)


def divider(y):
    return styled(MARGIN, y, INNER, 2, LINE)


def ends(y, gap):
    """The two ends of a ride with a line between them, as on the app's own trip details."""
    return [
        rect(MARGIN + 6, y, 28, 28, WHITE, 14),
        rect(MARGIN + 17, y + 36, 6, gap - 44, STREET),
        rect(MARGIN + 6, y + gap, 28, 28, PINK),
    ]


def money_row(y, words, slot, bold=False, words_slot=None):
    split = 540 if words_slot else 460
    return [
        text(MARGIN + 28, y, split, words, slot=words_slot, bold=bold, color=INK if bold else SOFT),
        text(MARGIN + split + 20, y, INNER - split - 48, slot=slot, bold=bold, align="RIGHT"),
    ]


def stat(x, y, width, slot, words):
    return [
        text(x, y, width, slot=slot, size=52, bold=True, align="CENTER"),
        text(x, y + 68, width, words, size=36, color=SOFT, align="CENTER"),
    ]
