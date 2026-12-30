import pathlib
import re
import sys
import xml.etree.ElementTree as ET

import pytest

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "pages")]

import rydeme  # noqa: E402
import flow  # noqa: E402
import kit  # noqa: E402
import rbf  # noqa: E402
import sample  # noqa: E402

SCREEN = rydeme.screen()


def same(a, b):
    return (a.tag, a.attrib, a.text or "", len(a)) == (b.tag, b.attrib, b.text or "", len(b)) and all(map(same, a, b))


@pytest.mark.parametrize("tree", [SCREEN, flow.flow()], ids=["screen", "flow"])
def test_the_file_reads_back_as_written(tree):
    assert same(rbf.from_bytes(rbf.to_bytes(tree)), tree)


def test_the_format_as_the_game_writes_it():
    tree = ET.fromstring('<A><b value="float:2.0"/><c type="d">e</c></A>')
    assert rbf.to_bytes(tree) == (
        b"RBF0\xfb\xff\x01\x00" b"\x00\x00\x01\x00A" + bytes(6) + b"\x01\x40\x01\x00b" + b"\0\0\0\0\0\0\0\x40"
        b"\x02\x00\x01\x00c" + b"\0\0\0\0\x01\0" + b"\x03\x60\x04\x00type\x01\x00d" + b"\xfd\xff\x02\0\0\0e\0" + b"\xff\xff\xff\xff"
    )


def test_pages_follow_the_rules_order():
    enum = re.search(r"enum class Page \{(.*?)\};", (ROOT / "src/rules/steps.h").read_text(), re.S).group(1)
    rules = [name.strip() for name in enum.split(",") if name.strip()]
    ours = ["".join(part.capitalize() for part in make.__name__.split("_")) for make in rydeme.PAGES]
    assert ours == [*rules, "Splash"]


def test_nothing_sends_the_words_that_break_the_phone():
    parameters = {e.text for e in SCREEN.iter("HashParameter")}
    assert parameters and all(p.startswith("LARPRYDEME_") for p in parameters)


def test_names_are_unique_and_lower_case_when_bound():
    names = [e.text for e in SCREEN.iter("Name")]
    fixed = {"focusable", "focus", "selectable", "navigable", "setFocus"}  # behaviours of each button and column
    repeated = {n for n in names if names.count(n) > 1} - fixed
    assert not repeated
    bound = [f"t_{name}" for name in kit.names.texts] + kit.names.switches + kit.names.numbers + kit.names.sizes + [f"{axis}_{name}" for name in kit.names.places for axis in "xy"]
    assert all(n == n.lower() for n in bound) and len(set(bound)) == len(bound)


def test_the_preview_has_words_for_every_slot():
    missing = {t for t in kit.names.texts if not t.startswith("button_")} - set(sample.WORDS)
    assert not missing
    assert [len(b) for b in sample.BUTTON_WORDS[:-1]] == [rydeme.BUTTONS_ON[m.__name__] for m in rydeme.PAGES[:-1]]


def pixels(element, name):
    found = element.find(f"LayoutParams/{name}")
    return float(found.get("value").split(":")[1]) if found is not None else None


@pytest.mark.parametrize("index", range(len(rydeme.PAGES) - 1), ids=[m.__name__ for m in rydeme.PAGES[:-1]])
def test_a_page_keeps_clear_of_its_buttons(index):
    name = rydeme.PAGES[index].__name__
    floor = rydeme.drawer_top(rydeme.BUTTONS_ON[name])
    panel = SCREEN.findall("Children/Item")[1 + index]  # the map comes first
    for part in panel.findall("Children/Item"):
        lines = 1
        if part.get("type") == "UIText":
            size = float(part.find("PointSize").get("value").split(":")[1])
            bottom = pixels(part, "topMargin") + size * 1.25 * lines
        else:
            bottom = pixels(part, "topMargin") + pixels(part, "height")
            if bottom >= kit.HEIGHT:
                continue  # a background
        assert bottom <= floor, ET.tostring(part)[:300]
