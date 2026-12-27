"""Writes the pages as C++: their bytes, and an enum for every name they bind to."""

import pathlib
import sys

HERE = pathlib.Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / "pages")]

import dasher  # noqa: E402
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


def header():
    screen, flow_file = rbf.to_bytes(dasher.screen()), rbf.to_bytes(flow.flow())
    pages = [camel(make.__name__) for make in dasher.PAGES]
    names = kit.names
    return "\n".join([
        "// Written by tools/make_pages.py from pages/. Do not edit.",
        "#pragma once",
        "namespace pages {",
        enum("Text", names.texts),
        enum("Number", names.numbers),
        enum("Switch", names.switches),
        enum("Size", names.sizes),
        f"enum class Shown {{ {', '.join(pages)} }};",
        f"inline constexpr int kShownCount = {len(pages)};",
        f"inline constexpr int kButtons = {dasher.BUTTONS};",
        f"inline constexpr int kButtonsOn[] = {{{', '.join(str(dasher.BUTTONS_ON[make.__name__]) for make in dasher.PAGES)}}};",
        data("kScreen", screen),
        data("kFlow", flow_file),
        "}  // namespace pages",
        "",
    ])


if __name__ == "__main__":
    out = pathlib.Path(sys.argv[1])
    out.parent.mkdir(parents=True, exist_ok=True)
    text = header()
    if not out.exists() or out.read_text() != text:
        out.write_text(text)
    names = kit.names
    print(f"{len(dasher.PAGES)} pages, {len(names.texts)} texts, {len(names.switches)} switches, {len(names.numbers)} numbers")
