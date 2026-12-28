"""Draws the pages in a browser page, from the same tree the game gets, with made-up words. preview.py OUT.html"""

import html
import pathlib
import sys

HERE = pathlib.Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / "pages")]

import hotbox  # noqa: E402
from sample import BUTTON_WORDS, SWITCHES_ON, WIDTHS, WORDS, has_map, spot  # noqa: E402

COLOURS = {
    "COLOR_PHONE_OS_RED": "#e42a20", "COLOR_HEAT": "#7a1919", "COLOR_TEXT_DARK_EMPHASIS_XHIGH": "#111111",
    "COLOR_TEXT_LIGHT_EMPHASIS_XHIGH": "#ffffff", "COLOR_TEXT_DARK_EMPHASIS_LOW": "#676767", "COLOR_PURE_WHITE": "#ffffff", "COLOR_PHONE_OS_GRAY_LIGHT": "#f2f2f7",
    "COLOR_GRAY_XXLIGHT": "#e6e6e6", "COLOR_PHONE_OS_BLUE": "#2a7efc", "COLOR_APP_FITNESS_PRIMARY": "#9fb1ba",
    "COLOR_APP_FITNESS_GREEN": "#54aa66", "COLOR_GRAY_LIGHT": "#ababab", "COLOR_APP_FITNESS_AMBER": "#ff8a00",
}


def value(element, path, default=None):
    found = element.find(path)
    return default if found is None else float(found.get("value").split(":")[1])


def bound(element, member):
    for item in element.findall("BindingSet/LinkRequests/Item"):
        if item.findtext("MemberPath/Path") == member:
            return item, item.findtext("BindingSetup/Path").removeprefix("ScriptDatastoreRoot.larphotbox.")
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
        return what == "shown" or (what == "filled" and shown[int(index)][0] != "Decline") or (what == "red" and shown[int(index)][1])
    return switch in SWITCHES_ON


ICON = pathlib.Path(__file__).resolve().parent.parent / "assets" / "icon.svg"


def draw(element, page):
    kind = element.get("type")
    item, name = bound(element, "Visible")
    if item is not None:
        if name == "page":
            if int(value(item, "Converter/TargetValue/value")) != page:
                return ""
        elif name == "^.^.BehaviorSet.Behaviors.focusable.Focused":
            return ""
        elif name == "map":
            if not has_map(hotbox.PAGES[page].__name__):
                return ""
        elif is_on(name, page) == (item.find("Converter/Invert") is not None):
            return ""
    x, y = value(element, "LayoutParams/leftMargin", 0), value(element, "LayoutParams/topMargin", 0)
    _, place = bound(element, "DependencyLayoutParams.Left")
    if place is not None:
        middle = spot(hotbox.PAGES[page].__name__, place.removeprefix("x_"))
        if middle is None:
            return ""
        x, y = middle[0] - value(element, "LayoutParams/width") / 2, middle[1] - value(element, "LayoutParams/height") / 2
    width, height = value(element, "LayoutParams/width"), value(element, "LayoutParams/height")
    if element.findtext("LayoutParams/verticalAlignment") == "VALIGN_BOTTOM":
        y = hotbox.button_area(hotbox.BUTTONS_ON[hotbox.PAGES[page].__name__])
    style = f"position:absolute;left:{x}px;top:{y}px;width:{width}px;" + (f"height:{height}px;" if height is not None else "")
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
        return f'<img src="{ICON.as_uri()}" style="{style}">'
    if kind == "UIText":
        points = value(element, "PointSize")
        multiline = element.findtext("ParagraphStyle") == "MULTILINE"
        weight = 700 if element.findtext("Style") == "PHONE_MESSAGING_CONTENT_CARD_TEXT" else 400
        style += (
            f"font:{weight} {points * 0.945}px/1.32 Inter,Arial,sans-serif;letter-spacing:.02em;color:{COLOURS[colour(element, page)]};"
            f"text-align:{element.findtext('HAlign').lower()};white-space:{'normal' if multiline else 'nowrap'};"
        )
        return f'<div class="text" style="{style}">{html.escape(words(element, page))}</div>'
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
    screen = hotbox.screen()
    phones = []
    for i, make in enumerate(hotbox.PAGES):
        body = "".join(draw(child, i) for child in screen.findall("Children/Item"))
        phones.append(f'<figure><div class="phone">{body}</div><figcaption>{make.__name__}</figcaption></figure>')
    pathlib.Path(sys.argv[1]).write_text(
        "<!doctype html><meta charset=utf-8><title>Hotbox pages</title><style>body{margin:16px;background:#222;color:#ddd;"
        "display:flex;flex-wrap:wrap;gap:16px;font:16px sans-serif}figure{margin:0;width:346px}"
        ".phone{position:relative;width:864px;height:1536px;overflow:hidden;transform:scale(.4);transform-origin:0 0;background:#fff;margin-bottom:-922px;border-radius:60px}"
        "figcaption{text-align:center;padding-top:6px}</style>" + "".join(phones)
        + "<script>for(const t of document.querySelectorAll('.text'))if(t.scrollWidth>t.clientWidth+1){t.style.outline='6px solid magenta';console.log('too wide: '+t.textContent)}</script>"
    )


if __name__ == "__main__":
    main()
