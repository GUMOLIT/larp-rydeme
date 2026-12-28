"""Pieces of a phone page in the game's layout language. A page is 864 x 1536 units; everything has a fixed place."""

import xml.etree.ElementTree as ET

WIDTH, HEIGHT = 864, 1536
NOWHERE = -400
ROOT = "ScriptDatastoreRoot.larphotbox"

RED = "COLOR_PHONE_OS_RED"
DARK_RED = "COLOR_HEAT"
INK = "COLOR_TEXT_DARK_EMPHASIS_XHIGH"
SOFT = "COLOR_TEXT_DARK_EMPHASIS_LOW"
WHITE = "COLOR_PURE_WHITE"
LIGHT_INK = "COLOR_TEXT_LIGHT_EMPHASIS_XHIGH"
PAPER = "COLOR_PHONE_OS_GRAY_LIGHT"
LINE = "COLOR_GRAY_XXLIGHT"
BLUE = "COLOR_PHONE_OS_BLUE"
WATER = "COLOR_APP_FITNESS_PRIMARY"
GREEN = "COLOR_APP_FITNESS_GREEN"

BOLD = "PHONE_MESSAGING_CONTENT_CARD_TEXT"
PLAIN = "PHONE_CONTACTS_TEXT_FOCUS_DISABLED"


class Names:
    """What the pages bind to: the plugin publishes exactly these."""

    def __init__(self):
        self.texts, self.numbers, self.switches, self.sizes = [], [], [], []
        self.places = {}  # and half the width and height of what stands there

    @staticmethod
    def _use(names, name):
        if name not in names:
            names.append(name)
        return name


names = Names()


def node(tag, *children, text=None, **attributes):
    element = ET.Element(tag, {key: str(value) for key, value in attributes.items()})
    element.text = text
    element.extend(child for child in children if child is not None)
    return element


def number(tag, value):
    return node(tag, value=f"float:{float(value)}")


def layout(x, y, width, height=None):
    return node(
        "LayoutParams",
        number("leftMargin", x),
        number("topMargin", y),
        number("width", width),
        number("height", height) if height is not None else None,
        node("widthContentMode", text="CONTENT_MODE_RAW"),
        node("heightContentMode", text="CONTENT_MODE_RAW" if height is not None else "CONTENT_MODE_AUTO"),
        node("horizontalAlignment", text="HALIGN_LEFT"),
        node("verticalAlignment", text="VALIGN_TOP"),
    )


def link(member, source, converter=None):
    return node(
        "Item",
        node("MemberPath", node("PathType", text="PATH_LOCAL"), node("Path", text=member)),
        node("BindingSetup", node("PathType", text="PATH_ABSOLUTE"), node("Path", text=f"{ROOT}.{source}")),
        converter,
    )


def links(*items):
    items = [item for item in items if item is not None]
    return node("BindingSet", node("LinkRequests", *items)) if items else None


def either(on_true, on_false):
    return node(
        "Converter", node("OnTrue", text=on_true), node("OnFalse", text=on_false), type="rage__fwuiBoolHashValueConversion"
    )


def equals(value):
    return node(
        "Converter",
        node("TargetValue", node("value", value=f"int:{value}"), type="rage__fwuiValueInt"),
        type="rage__fwuiBoolValueConversion",
    )


def shown_if(switch, unless=False):
    """UNLESS turns the switch around."""
    around = node("Converter", node("Invert", value="bool:true"), type="rage__fwuiBoolValueConversion") if unless else None
    return link("Visible", names._use(names.switches, switch), around) if switch else None


def live_label(slot, turn):
    return f"LARPHOTBOX_{slot.upper()}_{turn}"


def live_text(slot):
    """A page reads a label's words when the label changes, so new words go into the label not shown and the two swap."""
    names._use(names.texts, slot)
    return link("Text", f"t_{slot}", node(
        "Converter",
        node("Dictionary", *(node("Item", text=live_label(slot, turn), key=str(turn)) for turn in range(2))),
        type="rage__fwuiIntHashStringDictionaryConversion",
    ))


_count = 0


def _name(kind):
    global _count
    _count += 1
    return node("Name", text=f"{kind}_Hotbox_{_count}")


def corners(radius):
    return node("RadiusProperties", number("RadiusX", radius), number("RadiusY", radius)) if radius else None


def stroke(color, thickness):
    return node(
        "StrokeProperties",
        node("FillParameters", node("Color", text=color), type="rage__fwuiSolidColorParameters"),
        number("Thickness", thickness),
    )


def picture(x, y, size, texture, when=None):
    return node(
        "Item",
        layout(x, y, size, size),
        when and links(shown_if(when)),
        node("SpecializedLayoutParams", node("Stretch", text="FILL"), type="rage__fwuiStretchParams"),
        _name("IMG"),
        node("TiledTextureId", text=texture),
        type="UIImage",
    )


def rect(x, y, width, height, color, radius=0, alpha=None, edge=None, when=None, color_if=None):
    """COLOR_IF is (switch, colour when on, colour when off)."""
    bound = links(
        shown_if(when),
        link("Color", names._use(names.switches, color_if[0]), either(color_if[1], color_if[2])) if color_if else None,
    )
    fill = None
    if alpha is not None:
        solid = node("FillParameters", node("Color", text=color), node("Alpha", value=f"int:{alpha}"), type="rage__fwuiSolidColorParameters")
        fill = node("FillProperties", solid)
    return node(
        "Item",
        layout(x, y, width, height),
        bound,
        _name("RECT"),
        node("Color", text=color) if alpha is None else None,
        stroke(*edge) if edge else None,
        fill,
        corners(radius),
        type="UIRectangle",
    )


def meter(x, y, width, height, color, source, color_if=None, when=None):
    """The game's own bar, filled up to SOURCE of WIDTH. A width bound to a rectangle is read only once."""
    return node(
        "Item",
        layout(x, y, width, height),
        links(
            shown_if(when),
            link("Value", names._use(names.sizes, source)),
            link("FillColor", names._use(names.switches, color_if[0]), either(color_if[1], color_if[2])) if color_if else None,
        ),
        _name("METER"),
        corners(height / 2),
        node("EnableTrack", value="bool:true"),
        node("FillColor", text=color),
        node("TrackColor", text=LINE),
        number("StrokeThickness", 0),
        number("FillStrokeThickness", 0),
        number("Maximum", width),
        type="UIMeter",
    )


def text(x, y, width, words=None, slot=None, size=44, color=INK, bold=False, align="LEFT", lines=1, when=None, unless=False, color_if=None):
    """WORDS never change; SLOT is filled by the plugin."""
    bound = links(
        shown_if(when, unless),
        live_text(slot) if slot else None,
        link("Color", names._use(names.switches, color_if[0]), either(color_if[1], color_if[2])) if color_if else None,
    )
    return node(
        "Item",
        layout(x, y, width),
        bound,
        node("Style", text=BOLD if bold else PLAIN),
        _name("TXT"),
        node("RawText", text=words) if words else None,
        node("Color", text=color),
        node("PointSize", value=f"int:{size}"),
        node("HAlign", text=align),
        node("ParagraphStyle", text="MULTILINE") if lines > 1 else None,
        type="UIText",
    )


def two_colors(switch, on, off, *place, **looks):
    """The game doesn't repaint words whose colour changes, so each colour has its own."""
    return [text(*place, color=on, when=switch, **looks), text(*place, color=off, when=switch, unless=True, **looks)]


def panel(x, y, width, height, *children, visible=None, name=None):
    return node(
        "Item",
        layout(x, y, width, height),
        links(visible),
        node("Name", text=name) if name else _name("PAN"),
        node("Children", *children),
        type="rage__fwuiPanel",
    )


def placed(name, width, height, *parts, kind="rage__fwuiPanel"):
    """Something on a canvas whose middle the plugin moves around."""
    names.places[name] = (width / 2, height / 2)
    size = layout(0, 0, width, height)
    return node(
        "Item",
        size,
        links(link("DependencyLayoutParams.Left", f"x_{name}"), link("DependencyLayoutParams.Top", f"y_{name}")),
        node("DependencyLayoutParams", number("Left", NOWHERE), number("Top", NOWHERE), type="rage__CanvasChildParams"),
        _name("SPOT"),
        *parts,
        type=kind,
    )


def placed_dot(name, size, color):
    return placed(name, size, size, node("Color", text=color), corners(size / 2), kind="UIRectangle")


def canvas(width, height, *children, when=None):
    return node(
        "Item",
        layout(0, 0, width, height),
        links(shown_if(when)),
        node("Name", text="CV_Hotbox_Map"),
        node("Children", *children),
        type="rage__fwuiCanvas",
    )


def page(index, name, *children):
    names._use(names.numbers, "page")
    return panel(0, 0, WIDTH, HEIGHT, *children, visible=link("Visible", "page", equals(index)), name=f"PAN_Page_{name}")
