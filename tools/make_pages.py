"""Writes the pages as C++: their bytes, and an enum for every name they bind to."""

import pathlib
import sys

HERE = pathlib.Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / "pages")]

import hotbox  # noqa: E402
import flow  # noqa: E402
import kit  # noqa: E402
import rbf  # noqa: E402


def camel(name):
    return "".join(part.capitalize() for part in name.split("_"))


def enum(kind, values):
    names = ", ".join(camel(v) for v in values)
    texts = ", ".join(f'"{v}"' for v in values)
    return (
        f"enum class {kind} {{ {names} }};\n"
        f"inline constexpr const char* k{kind}Names[] = {{{texts}}};\n"
        f"inline constexpr int k{kind}Count = {len(values)};\n"
    )


def data(name, content):
    rows = [", ".join(str(b) for b in content[i : i + 32]) for i in range(0, len(content), 32)]
    body = ",\n".join(rows)
    return f"inline constexpr unsigned char {name}[] = {{\n{body}}};\n"


HEADER = ["// Written by tools/make_pages.py from pages/. Do not edit.", "#pragma once", "namespace pages {"]


def bytes_header(screen):
    return "\n".join([*HEADER, data("kScreen", rbf.to_bytes(screen)), data("kFlow", rbf.to_bytes(flow.flow())), "}  // namespace pages", ""])


def names_header():
    pages = [camel(make.__name__) for make in hotbox.PAGES]
    names = kit.names
    return "\n".join([
        *HEADER,
        enum("Text", names.texts),
        enum("Number", names.numbers),
        enum("Switch", names.switches),
        enum("Size", names.sizes),
        enum("Place", list(names.places)),
        *(f"inline constexpr int k{camel(kind)}Count = {sum(name.rpartition('_')[0] == kind for name in names.places)};" for kind in ("street", "to_store", "to_door", "hotspot")),
        f"inline constexpr float kHalfWidth[] = {{{', '.join(f'{w}f' for w, _ in names.places.values())}}};",
        f"inline constexpr float kHalfHeight[] = {{{', '.join(f'{h}f' for _, h in names.places.values())}}};",
        f"enum class Shown {{ {', '.join(pages)} }};",
        f"inline constexpr int kShownCount = {len(pages)};",
        f"inline constexpr int kButtons = {hotbox.BUTTONS};",
        f"inline constexpr int kButtonsOn[] = {{{', '.join(str(hotbox.BUTTONS_ON[make.__name__]) for make in hotbox.PAGES)}}};",
        "}  // namespace pages",
        "",
    ])


def write_if_new(path, text):
    if not path.exists() or path.read_text() != text:
        path.write_text(text)


if __name__ == "__main__":
    out = pathlib.Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    screen = hotbox.screen()  # building it collects the names
    write_if_new(out / "pages.h", names_header())
    write_if_new(out / "pages_data.h", bytes_header(screen))
    icon = (HERE.parent / "assets" / "icon.bc7").read_bytes()
    write_if_new(out / "icon_data.h", "\n".join([*HEADER, data("kIcon", icon), "}  // namespace pages", ""]))
    names = kit.names
    print(f"{len(hotbox.PAGES)} pages, {len(names.texts)} texts, {len(names.switches)} switches, {len(names.numbers)} numbers")
