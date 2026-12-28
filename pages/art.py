"""Drawings and rows that several pages share."""

from kit import *

MARGIN = 40
INNER = WIDTH - 2 * MARGIN


MAP_HEIGHT = 560
ROAD_DOTS, STREET_DOTS, HOTSPOTS = 60, 160, 4


def live_map():
    """One map for all pages that show one. The plugin draws the roads with dots and moves the pins."""

    def pin(name, letter, color):
        return placed(
            name, 68, 68,
            node("Children", rect(0, 0, 68, 68, color, 34, edge=(WHITE, 5)), text(0, 7, 68, letter, size=40, color=LIGHT_INK, bold=True, align="CENTER")),
        )

    def hotspot(name):
        return placed(name, 96, 96, node("Children", rect(0, 0, 96, 96, RED, 48, alpha=22), picture(20, 20, 56, "APP_ICON_REMINDER")))

    driver = [rect(0, 0, 88, 88, BLUE, 44, alpha=20), rect(22, 22, 44, 44, WHITE, 22), rect(29, 29, 30, 30, BLUE, 15)]
    return panel(
        0, 0, WIDTH, MAP_HEIGHT,
        rect(0, 0, WIDTH, MAP_HEIGHT, LINE),
        canvas(
            WIDTH, MAP_HEIGHT,
            *(placed_dot(f"street_{i}", 26, WHITE) for i in range(STREET_DOTS)),
            *(placed_dot(f"to_store_{i}", 16, INK) for i in range(ROAD_DOTS)),
            *(placed_dot(f"to_door_{i}", 16, RED) for i in range(ROAD_DOTS)),
            *(hotspot(f"hotspot_{i}") for i in range(HOTSPOTS)),
            pin("second_door", "2", RED),
            pin("door", "D", RED),
            pin("store", "P", INK),
            placed("driver", 88, 88, node("Children", *driver)),
        ),
        visible=shown_if("map"),
        name="PAN_Hotbox_Map",
    )


def sheet(top):
    """The white sheet over a map's lower part; its lower corners lie off the page."""
    return [rect(0, top - 6, WIDTH, HEIGHT - top + 80, LINE, 48), rect(0, top, WIDTH, HEIGHT - top + 80, WHITE, 48)]


def paper(title):
    return [
        rect(0, 0, WIDTH, HEIGHT, WHITE),
        text(MARGIN, 84, INNER, title, size=68, bold=True),
    ]


def card(y, height):
    return rect(MARGIN, y, INNER, height, WHITE, 20, edge=(LINE, 3))


def divider(y):
    return rect(MARGIN, y, INNER, 3, LINE)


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
