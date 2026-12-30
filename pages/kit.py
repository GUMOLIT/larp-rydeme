"""Pieces of a phone page in the game's layout language. A page is 864 x 1536 units; everything has a fixed place."""

import xml.etree.ElementTree as ET

WIDTH, HEIGHT = 864, 1536
NOWHERE = -400
ROOT = "ScriptDatastoreRoot.larprydeme"

# RydeMe's own colours, as its app for passengers has them.
PINK = "COLOR_APP_TAXI_PRIMARY"
NIGHT = "COLOR_APP_TAXI_PRIMARY_BACKGROUND"
CARD = "COLOR_APP_TAXI_SECONDARY_BACKGROUND"
INK = "COLOR_TEXT_LIGHT_EMPHASIS_HIGH"
SOFT = "COLOR_OS_GRAY_MID"
WHITE = "COLOR_PURE_WHITE"
STREET = "COLOR_TEXT_DARK_EMPHASIS_LOW"
RED = "COLOR_PHONE_OS_RED"
GREEN = "COLOR_APP_FITNESS_GREEN"

# And the looks its own pages are made of.
BOLD = "TAXI_APP_PRIMARY_TEXT"
PLAIN = "TAXI_APP_SECONDARY_TEXT"
BAR_TEXT = "TAXI_APP_NAVIGATION_BAR_TEXT"
BAR_ARROW = "TAXI_APP_NAVIGATION_CHEVRON"
BAR_LINE = "TAXI_APP_NAVIGATION_BAR_DIVIDER"
LINE = "TAXI_APP_DIVIDER"
OUTLINE = "TAXI_APP_BACKGROUND_OUTLINE"


class Names:
    """What the pages bind to: the plugin publishes exactly these."""

    def __init__(self):
        self.texts, self.numbers, self.switches, self.sizes = [], [], [], []
        self.places = {}  # and half the width and height of what stands there

    @staticmethod
    def use(names, name):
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
    return link("Visible", names.use(names.switches, switch), around) if switch else None


def live_label(slot, turn):
    return f"LARPRYDEME_{slot.upper()}_{turn}"


def live_text(slot):
    """A page reads a label's words when the label changes, so new words go into the label not shown and the two swap."""
    names.use(names.texts, slot)
    return link("Text", f"t_{slot}", node(
        "Converter",
        node("Dictionary", *(node("Item", text=live_label(slot, turn), key=str(turn)) for turn in range(2))),
        type="rage__fwuiIntHashStringDictionaryConversion",
    ))


_count = 0


def _name(kind):
    global _count
    _count += 1
    return node("Name", text=f"{kind}_RydeMe_{_count}")


def corners(radius):
    return node("RadiusProperties", number("RadiusX", radius), number("RadiusY", radius)) if radius else None


def stroke(color, thickness):
    return node(
        "StrokeProperties",
        node("FillParameters", node("Color", text=color), type="rage__fwuiSolidColorParameters"),
        number("Thickness", thickness),
    )


def picture(x, y, width, texture, height=None, when=None, style=None):
    """A picture of the phone's, or a blip of the game's map."""
    is_blip = texture.startswith("BLIP_")
    return node(
        "Item",
        layout(x, y, width, height or width),
        when and links(shown_if(when)),
        node("SpecializedLayoutParams", node("Stretch", text="FILL"), type="rage__fwuiStretchParams"),
        node("Style", text=style) if style else None,
        _name("IMG"),
        node("TextureDictionary", text="blips") if is_blip else None,
        node("Texture" if is_blip else "TiledTextureId", text=texture),
        type="UIImage",
    )


def rect(x, y, width, height, color, radius=0, alpha=None, edge=None, when=None, color_if=None, visible=None, place=None):
    """COLOR_IF is (switch, colour when on, colour when off), VISIBLE a link of its own, PLACE a layout of its own."""
    bound = links(
        visible if visible is not None else shown_if(when),
        link("Color", names.use(names.switches, color_if[0]), either(color_if[1], color_if[2])) if color_if else None,
    )
    fill = None
    if alpha is not None:
        solid = node("FillParameters", node("Color", text=color), node("Alpha", value=f"int:{alpha}"), type="rage__fwuiSolidColorParameters")
        fill = node("FillProperties", solid)
    return node(
        "Item",
        place if place is not None else layout(x, y, width, height),
        bound,
        _name("RECT"),
        node("Color", text=color) if alpha is None else None,
        stroke(*edge) if edge else None,
        fill,
        corners(radius),
        type="UIRectangle",
    )


def masked(x, y, width, height, radius, *children):
    """A panel whose corners are cut round, pictures and all, the way the game does it."""
    inside = panel(0, 0, width, height, *children)
    mask = node(
        "Item",
        layout(0, 0, width, height),
        node("BehaviorSet", node("Behaviors", node("Item", node("Context", node("Path", text=f"^.{inside.findtext('Name')}")), type="uiMaskBehavior"))),
        _name("MASK"),
        corners(radius),
        type="UIRectangle",
    )
    return panel(x, y, width, height, mask, inside)


def styled(x, y, width, height, style):
    """A rectangle that looks as the game's style says."""
    return node("Item", layout(x, y, width, height), node("Style", text=style), _name("RECT"), type="UIRectangle")


def meter(x, y, width, height, color, source, color_if=None, when=None):
    """The game's own bar, filled up to SOURCE of WIDTH. A width bound to a rectangle is read only once."""
    return node(
        "Item",
        layout(x, y, width, height),
        links(
            shown_if(when),
            link("Value", names.use(names.sizes, source)),
            link("FillColor", names.use(names.switches, color_if[0]), either(color_if[1], color_if[2])) if color_if else None,
        ),
        _name("METER"),
        corners(height / 2),
        node("EnableTrack", value="bool:true"),
        node("FillColor", text=color),
        node("TrackColor", text=CARD),
        number("StrokeThickness", 0),
        number("FillStrokeThickness", 0),
        number("Maximum", width),
        type="UIMeter",
    )


def text(x, y, width, words=None, slot=None, size=44, color=INK, bold=False, align="LEFT", lines=1, when=None, unless=False, color_if=None, style=None):
    """WORDS never change; SLOT is filled by the plugin."""
    bound = links(
        shown_if(when, unless),
        live_text(slot) if slot else None,
        link("Color", names.use(names.switches, color_if[0]), either(color_if[1], color_if[2])) if color_if else None,
    )
    return node(
        "Item",
        layout(x, y, width),
        bound,
        node("Style", text=style or (BOLD if bold else PLAIN)),
        _name("TXT"),
        node("RawText", text=words) if words else None,
        node("Color", text=color),
        node("PointSize", value=f"int:{size}"),
        node("HAlign", text=align),
        node("VAlign", text="TOP"),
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
        node("Name", text="CV_RydeMe_Map"),
        node("Children", *children),
        type="rage__fwuiCanvas",
    )


def page(index, name, *children):
    names.use(names.numbers, "page")
    return panel(0, 0, WIDTH, HEIGHT, *children, visible=link("Visible", "page", equals(index)), name=f"PAN_Page_{name}")
