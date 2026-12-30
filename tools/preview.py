"""Draws the pages in a browser page, from the same tree the game gets, with made-up words. preview.py OUT.html"""

import html
import os
import pathlib
import sys

HERE = pathlib.Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / "pages")]

import rydeme  # noqa: E402
from flow import TEXTURES  # noqa: E402
from sample import BUTTON_WORDS, SWITCHES_ON, WIDTHS, WORDS, has_map, spot  # noqa: E402

COLOURS = {
    "COLOR_APP_TAXI_PRIMARY": "#ff5693", "COLOR_APP_TAXI_PRIMARY_BACKGROUND": "#181e36", "COLOR_APP_TAXI_SECONDARY_BACKGROUND": "#30354b",
    "COLOR_TEXT_LIGHT_EMPHASIS_HIGH": "#f9f9f9", "COLOR_OS_GRAY_MID": "#c3c3ca", "COLOR_PURE_WHITE": "#ffffff",
    "COLOR_TEXT_DARK_EMPHASIS_LOW": "#676767", "COLOR_PHONE_OS_RED": "#e42a20",
    "COLOR_APP_FITNESS_GREEN": "#54aa66",
}

# What the game's styles are: a colour and how much of it.
STYLES = {
    "TAXI_APP_DIVIDER": "background:#c3c3ca4d;", "TAXI_APP_NAVIGATION_BAR_DIVIDER": "background:#181e3680;",
    "TAXI_APP_BACKGROUND_OUTLINE": "box-sizing:border-box;border:4px solid #ff5693;border-radius:24px;",
    "TAXI_APP_NAVIGATION_CHEVRON": "filter:brightness(0) opacity(.85);",
}


def value(element, path, default=None):
    found = element.find(path)
    return default if found is None else float(found.get("value").split(":")[1])


def bound(element, member):
    for item in element.findall("BindingSet/LinkRequests/Item"):
        if item.findtext("MemberPath/Path") == member:
            return item, item.findtext("BindingSetup/Path").removeprefix("ScriptDatastoreRoot.larprydeme.")
    return None, None


def words(element, page):
    _, name = bound(element, "Text")
    if name is None:
        return element.findtext("RawText", "")
    slot = name.removeprefix("t_")
    if slot.startswith("button_"):
        shown = BUTTON_WORDS[page]
        index = int(slot[-1])
        return shown[index][0] if index < len(shown) else ""
    return WORDS[slot]


def colour(element, page, member="Color"):
    item, switch = bound(element, member)
    if item is None:
        return element.findtext(member) or element.findtext("FillProperties/FillParameters/Color")
    return item.findtext("Converter/OnTrue" if is_on(switch, page) else "Converter/OnFalse")


def is_on(switch, page):
    if switch.startswith("button_"):
        _, index, what = switch.split("_")
        shown = BUTTON_WORDS[page]
        if int(index) >= len(shown):
            return False
        return what == "shown" or shown[int(index)][1]
    if switch in ("choices", "drawer"):
        choosing = rydeme.PAGES[page] is rydeme.choose_product
        return choosing if switch == "choices" else bool(BUTTON_WORDS[page]) and not choosing
    return switch in SWITCHES_ON


# The game's own pictures are not in this folder: RYDEME_PICTURES names one with them as NAME.png. Grey boxes otherwise.
PICTURES = os.environ.get("RYDEME_PICTURES")


FIRST_RINGS = []  # the thumb stands on the first of each page


def draw(element, page):
    kind = element.get("type")
    item, name = bound(element, "Visible")
    if item is not None:
        if name == "page":
            if int(value(item, "Converter/TargetValue/value")) != page:
                return ""
        elif name == "^.^.BehaviorSet.Behaviors.focusable.Focused":
            if element not in FIRST_RINGS:
                return ""
        elif name == "map":
            if not has_map(rydeme.PAGES[page].__name__):
                return ""
        elif is_on(name, page) == (item.find("Converter/Invert") is not None):
            return ""
    x, y = value(element, "LayoutParams/leftMargin", 0), value(element, "LayoutParams/topMargin", 0)
    _, place = bound(element, "DependencyLayoutParams.Left")
    if place is not None:
        middle = spot(rydeme.PAGES[page].__name__, place.removeprefix("x_"))
        if middle is None:
            return ""
        x, y = middle[0] - value(element, "LayoutParams/width") / 2, middle[1] - value(element, "LayoutParams/height") / 2
    width, height = value(element, "LayoutParams/width"), value(element, "LayoutParams/height")
    vertical = element.findtext("LayoutParams/verticalAlignment")
    if vertical == "VALIGN_BOTTOM":
        y, width = rydeme.drawer_top(rydeme.BUTTONS_ON[rydeme.PAGES[page].__name__]), rydeme.WIDTH
        height = rydeme.HEIGHT - y
    elif vertical == "VALIGN_STRETCH":
        width, height = rydeme.WIDTH, rydeme.HEIGHT
    style = f"position:absolute;left:{x}px;top:{y}px;width:{width}px;" + (f"height:{height}px;" if height is not None else "")
    style += STYLES.get(element.findtext("Style"), "")
    if element.find("BehaviorSet/Behaviors/Item[@type='uiMaskBehavior']") is not None:
        return ""  # its panel is cut in the game; the preview cuts the picture below
    if kind == "UIRectangle" and element.findtext("Style"):
        return f'<div style="{style}"></div>'
    if kind == "UIRectangle":
        alpha = value(element, "FillProperties/FillParameters/Alpha", 100)
        style += f"background:{COLOURS[colour(element, page)]}{int(alpha * 2.55):02x};border-radius:{value(element, 'RadiusProperties/RadiusX', 0)}px;"
        thick = value(element, "StrokeProperties/Thickness")
        if thick:
            style += f"box-shadow:inset 0 0 0 {thick}px {COLOURS[element.findtext('StrokeProperties/FillParameters/Color')]};"
        return f'<div style="{style}"></div>'
    if kind == "UIMeter":
        _, source = bound(element, "Value")
        style += f"background:{COLOURS[element.findtext('TrackColor')]};border-radius:{height / 2}px;"
        fill = f"width:{WIDTHS[source]}px;height:{height}px;background:{COLOURS[colour(element, page, 'FillColor')]};border-radius:{height / 2}px;"
        return f'<div style="{style}"><div style="{fill}"></div></div>'
    if kind == "UIImage":
        name = element.findtext("Texture") or element.findtext("TiledTextureId")
        assert name in TEXTURES or element.findtext("TextureDictionary") == "blips", name
        if not PICTURES:
            return f'<div style="{style}background:#8888"></div>'
        return f'<img src="{(pathlib.Path(PICTURES) / (name.lower() + ".png")).as_uri()}" style="{style}">'
    if kind == "UIText":
        points = value(element, "PointSize")
        multiline = element.findtext("ParagraphStyle") == "MULTILINE"
        weight = 700 if element.findtext("Style") != "TAXI_APP_SECONDARY_TEXT" else 400
        style += (
            f"font:{weight} {points * 0.945}px/1.32 Inter,Arial,sans-serif;letter-spacing:.02em;color:{COLOURS[colour(element, page)]};"
            f"text-align:{element.findtext('HAlign').lower()};white-space:{'normal' if multiline else 'nowrap'};"
        )
        return f'<div class="text" style="{style}">{html.escape(words(element, page))}</div>'
    mask = element.find("Children/Item/BehaviorSet/Behaviors/Item[@type='uiMaskBehavior']/../../..")
    if mask is not None:
        style += f"overflow:hidden;border-radius:{value(mask, 'RadiusProperties/RadiusX')}px;"
    inner = "".join(draw(child, page) for child in element.findall("Children/Item"))
    if kind == "rage__fwuiStackPanel":
        rows, at = "", 0
        for child in element.findall("Children/Item"):
            drawn = draw(child, page)
            if drawn:
                rows += f'<div style="position:absolute;top:{at}px">{drawn}</div>'
                at += value(child, "LayoutParams/height") + value(element, "SpecializedLayoutParams/padding")
        inner = rows
    return f'<div style="{style}">{inner}</div>'


def main():
    screen = rydeme.screen()
    for item in screen.iter("Item"):
        if item.findtext("Name") in ("BTN_RydeMe_0", "BTN_RydeMe_Choice_0"):
            FIRST_RINGS.append(item.findall("Children/Item")[-1])
    phones = []
    for i, make in enumerate(rydeme.PAGES):
        body = "".join(draw(child, i) for child in screen.findall("Children/Item"))
        phones.append(f'<figure><div class="phone">{body}</div><figcaption>{make.__name__}</figcaption></figure>')
    pathlib.Path(sys.argv[1]).write_text(
        "<!doctype html><meta charset=utf-8><title>RydeMe pages</title><style>body{margin:16px;background:#222;color:#ddd;"
        "display:flex;flex-wrap:wrap;gap:16px;font:16px sans-serif}figure{margin:0;width:346px}"
        ".phone{position:relative;width:864px;height:1536px;overflow:hidden;transform:scale(.4);transform-origin:0 0;background:#fff;margin-bottom:-922px;border-radius:60px}"
        "figcaption{text-align:center;padding-top:6px}</style>" + "".join(phones)
        + "<script>for(const t of document.querySelectorAll('.text'))if(t.scrollWidth>t.clientWidth+1){t.style.outline='6px solid magenta';console.log('too wide: '+t.textContent)}</script>"
    )


if __name__ == "__main__":
    main()
