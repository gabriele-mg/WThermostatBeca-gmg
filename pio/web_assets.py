#!/usr/bin/env python3
import argparse
import gzip
import os
import re
import sys


def _strip_css(text: str) -> str:
    # Remove CSS /* ... */ comments safely, trim indentation & blank lines
    text = re.sub(r"/\*[\s\S]*?\*/", "", text)
    lines = [ln.strip() for ln in text.splitlines()]
    return "\n".join(ln for ln in lines if ln) + "\n"


def _strip_js(text: str) -> str:
    # Strip full-line // comments and leading whitespace without touching URLs inside strings
    out = []
    for raw in text.splitlines():
        ln = raw.strip()
        if not ln or ln.startswith("//"):
            continue
        out.append(ln)
    return "\n".join(out) + "\n"


def _format_c_array(name: str, payload: bytes) -> str:
    lines = [f"const uint8_t {name}[] PROGMEM = {{"]
    for i in range(0, len(payload), 16):
        chunk = ", ".join(f"0x{b:02x}" for b in payload[i:i + 16])
        comma = "," if i + 16 < len(payload) else ""
        lines.append(f"  {chunk}{comma}")
    lines.append("};")
    lines.append(f"const size_t {name}_LEN = sizeof({name});")
    lines.append("")
    return "\n".join(lines)


def generate_header(project_dir: str, out_dir: str) -> str:
    ui_dir = os.path.join(project_dir, "ui")
    assets = [
        ("GMG_STYLE_CSS_GZ", [os.path.join(ui_dir, "style.css")], _strip_css),
        ("GMG_COMMON_JS_GZ", [os.path.join(ui_dir, "common.js")], _strip_js),
        (
            "GMG_HOME_JS_GZ",
            [os.path.join(ui_dir, "dial.js"), os.path.join(ui_dir, "home.js")],
            _strip_js,
        ),
        ("GMG_SCHEDULES_JS_GZ", [os.path.join(ui_dir, "schedules.js")], _strip_js),
        ("GMG_WEBLOG_JS_GZ", [os.path.join(ui_dir, "weblog.js")], _strip_js),
    ]

    parts = [
        "#ifndef GMG_WEB_ASSETS_GZ_H",
        "#define GMG_WEB_ASSETS_GZ_H",
        "",
        "#include <Arduino.h>",
        "#include <stddef.h>",
        "#include <stdint.h>",
        "",
    ]

    summary = []
    for sym, paths, transformer in assets:
        raw_chunks = []
        for p in paths:
            with open(p, "r", encoding="utf-8") as fh:
                raw_chunks.append(fh.read())
        combined = transformer("\n".join(raw_chunks)).encode("utf-8")
        gz_bytes = gzip.compress(combined, compresslevel=9, mtime=0)
        parts.append(f"// {', '.join(os.path.basename(p) for p in paths)}: {len(combined)} -> {len(gz_bytes)} bytes gz")
        parts.append(_format_c_array(sym, gz_bytes))
        summary.append(f"{sym}={len(gz_bytes)}B")

    parts.append("#endif // GMG_WEB_ASSETS_GZ_H")
    content = "\n".join(parts) + "\n"

    os.makedirs(out_dir, exist_ok=True)
    header_path = os.path.join(out_dir, "web_assets_gz.h")
    existing = None
    if os.path.exists(header_path):
        with open(header_path, "r", encoding="utf-8") as fh:
            existing = fh.read()
    if existing != content:
        with open(header_path, "w", encoding="utf-8") as fh:
            fh.write(content)
    print(f"[web_assets] {' '.join(summary)} -> {header_path}")
    return header_path


def _pio_hook():
    Import("env")  # type: ignore[name-defined]
    project_dir = env.subst("$PROJECT_DIR")  # type: ignore[name-defined]
    gen_dir = os.path.join(env.subst("$BUILD_DIR"), "generated")  # type: ignore[name-defined]
    generate_header(project_dir, gen_dir)
    env.Append(CPPPATH=[gen_dir])  # type: ignore[name-defined]
    try:
        Import("projenv")  # type: ignore[name-defined]
        projenv.Append(CPPPATH=[gen_dir])  # type: ignore[name-defined]
    except Exception:
        pass


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Pack ui/ CSS and JS assets into PROGMEM gzip C header")
    parser.add_argument("--project", default=os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    parser.add_argument("--out", required=True)
    args = parser.parse_args()
    generate_header(args.project, args.out)
else:
    try:
        Import("env")  # type: ignore[name-defined] # noqa: F821
    except NameError:
        pass
    else:
        _pio_hook()
