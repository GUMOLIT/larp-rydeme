"""Drawings and rows that several pages share."""

from kit import *

MARGIN = 40
INNER = WIDTH - 2 * MARGIN


def city_map(height, zone=True):
    streets = [rect(0, y, WIDTH, 14, WHITE) for y in range(90, height, 150)]
    avenues = [rect(x, 0, 14, height, WHITE) for x in (70, 210, 350, 490, 630)]
    parts = [
        rect(0, 0, WIDTH, height, PAPER),
        *streets,
        *avenues,
        rect(420, 0, 26, height, LINE),
        rect(0, 312, 700, 26, LINE),
        rect(724, 0, 140, height, WATER, alpha=45),
        rect(684, 0, 40, height, WATER, alpha=20),
    ]
    if zone:
        parts += [
            rect(0, 0, 210, height, RED, alpha=8, edge=(RED, 2)),
            rect(217, 150, 413, height - 150, RED, alpha=18, edge=(DARK_RED, 5)),
        ]
    return parts


def dot(x, y):
    return [rect(x - 44, y - 44, 88, 88, BLUE, 44, alpha=20), rect(x - 22, y - 22, 44, 44, WHITE, 22), rect(x - 15, y - 15, 30, 30, BLUE, 15)]


def pin(x, y, letter, color):
    return [
        rect(x - 34, y - 34, 68, 68, color, 34, edge=(WHITE, 5)),
        text(x - 34, y - 27, 68, letter, size=40, color=LIGHT_INK, bold=True, align="CENTER"),
    ]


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
