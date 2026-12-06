#!/usr/bin/env python3
"""Parity: the three content-conversion ports vs LIVE Python.

These replace a STRING-SCANNER fake (`antr_convert_content_part_to_anthropic(const char *)` that searched raw JSON
for `"url"` and sliced to the next quote) and two print-stubs that echoed their input and returned.

    _convert_content_part_to_anthropic   one OpenAI-style part -> one Anthropic block (None dropped)
    _convert_content_to_anthropic        a list -> blocks with the None results removed; non-lists pass THROUGH
    _content_parts_to_anthropic_blocks   tool-message parts -> tool_result inner blocks (text + image only)

Rules worth breaking, all fixtured:
  * a text/input_text part is REBUILT from whitelisted fields; citations ride along only for type "text";
  * a `data:` URL becomes a base64 source with the media type parsed from the header, and `image/jpg` normalises
    to `image/jpeg`, while a NON-image mime defaults to `image/jpeg`;
  * an inline subtype Anthropic rejects (svg+xml, bmp, tiff) becomes a TEXT PLACEHOLDER — one such block once
    400'd every replay of a whole history. This port has no rasteriser, so SVG always takes the placeholder;
    Python rasterises it to PNG when one is installed. Stated divergence, fixtured as the placeholder;
  * a JSON null part is DROPPED (it is Python's None), and a non-dict part renders as str(part) — where a bool is
    "True"/"False", not JSON's "true";
  * cache_control is carried with setdefault.

Usage: python tests/test_anthropic_content_convert_parity.py
"""
from __future__ import annotations

import json
import os
import re
import shutil
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC") or os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "gcc.exe")
OBJCOPY = os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "objcopy.exe")
PYBIN = os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), ".venv", "Scripts", "python.exe")
WS = os.environ.get("HERMES_WS", (r"C:\Users\eman5\AppData\Local\hermes\installs\6f623c1c0ce6b8d1" r"\environments\604f24761f31407bb4ee85fcd7acfe20\workspace"))

PNG_DATA = "data:image/png;base64,iVBORw0KGgoAAAANSUhEUg=="
JPG_DATA = "data:image/jpg;base64,/9j/4AAQSkZJRg=="
SVG_DATA = "data:image/svg+xml;base64,PHN2Zy8+"
ODD_DATA = "data:application/octet-stream;base64,AAAA"

PART_CASES = [
    {"type": "text", "text": "hello", "citations": [{"x": 1}], "parsed_output": "dropped"},
    {"type": "input_text", "text": "no cits", "citations": [{"x": 1}]},
    {"type": "image_url", "image_url": {"url": "https://example.com/a.png"}},
    {"type": "image_url", "image_url": "https://example.com/b.png"},
    {"type": "image_url", "image_url": {"url": PNG_DATA}},
    {"type": "image_url", "image_url": {"url": JPG_DATA}},
    {"type": "image_url", "image_url": {"url": SVG_DATA}},
    {"type": "image_url", "image_url": {"url": ODD_DATA}},
    {"type": "input_image", "image_url": {"url": PNG_DATA}},
    {"type": "thinking", "thinking": "t", "signature": "s"},
    {"type": "text", "text": "cached", "cache_control": {"type": "ephemeral"}},
    "a bare string part",
    42,
    True,
    None,
]

CONTENT_CASES = [
    [{"type": "text", "text": "a"}, None, {"type": "text", "text": "b"}],
    "not a list",
    [],
    [42, "s", {"type": "image_url", "image_url": {"url": PNG_DATA}}],
]

PARTS_CASES = [
    [{"type": "text", "text": "ok"}, {"type": "image_url", "image_url": {"url": PNG_DATA}},
     {"type": "thinking", "thinking": "dropped"}, {"type": "text", "text": ""}],
    "not a list",
]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
import agent.anthropic_message_convert as m
parts, contents, toolparts = json.load(sys.stdin)
print(json.dumps([
    [m._convert_content_part_to_anthropic(p) for p in parts],
    [m._convert_content_to_anthropic(c) for c in contents],
    [m._content_parts_to_anthropic_blocks(p) for p in toolparts],
]))
'''

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include "hermes_json.h"
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
json_t *antr_convert_content_part_to_anthropic(const json_t *part);
json_t *antr_convert_content_to_anthropic(const json_t *content);
json_t *antr_content_parts_to_anthropic_blocks(const json_t *parts);
static char *slurp(const char *p) {
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = (char *)malloc((size_t)n + 1); size_t q = fread(b, 1, (size_t)n, f); b[q] = '\0';
    fclose(f); return b;
}
static void emit(json_t *v) {
    if (!v) { fputs("null", stdout); return; }
    char *s = json_serialize(v);
    fputs(s ? s : "null", stdout);
    if (s) free(s);
}
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    _setmode(_fileno(stdout), _O_BINARY);
    char *in = slurp(argv[1]); if (!in) return 4;
    json_t *doc = json_parse(in, NULL);
    if (!doc || doc->type != JSON_ARRAY || doc->c.count != 3) return 5;
    fputc('[', stdout);
    for (int k = 0; k < 3; k++) {
        json_t *arr = doc->c.items[k];
        fputc('[', stdout);
        for (size_t i = 0; arr && arr->type == JSON_ARRAY && i < arr->c.count; i++) {
            if (i) fputs(", ", stdout);
            json_t *one = arr->c.items[i];
            json_t *r = NULL;
            if (k == 0) r = antr_convert_content_part_to_anthropic(one);
            else if (k == 1) r = antr_convert_content_to_anthropic(one);
            else r = antr_content_parts_to_anthropic_blocks(one);
            emit(r);
            if (r) json_free(r);
        }
        fputc(']', stdout);
        if (k < 2) fputs(", ", stdout);
    }
    fputc(']', stdout);
    return 0;
}
"""


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    obj = os.path.join(REPO, "src", "agent", "anthropic_adapter_ports.o")
    if not os.path.isfile(obj):
        print(f"missing {obj}", file=sys.stderr)
        return 2
    glob = os.path.join(bindir, "ccv_glob.o")
    shutil.copyfile(obj, glob)
    for sym in ("antr_convert_content_part_to_anthropic", "antr_convert_content_to_anthropic",
                "antr_content_parts_to_anthropic_blocks"):
        r = subprocess.run([OBJCOPY, f"--globalize-symbol={sym}", glob], capture_output=True, text=True)
        if r.returncode != 0:
            print(r.stderr[-600:], file=sys.stderr)
            return 2
    src = os.path.join(bindir, "ccv_drv.c")
    exe = os.path.join(bindir, "ccv_drv.exe")
    stub = os.path.join(bindir, "ccv_stubs.c")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    inc = ["-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
           "-I", os.path.join(REPO, "lib", "libjson")]
    stubs: list[str] = []
    jsonc = os.path.join(REPO, "lib", "libjson", "json.c")
    while True:
        extra = [stub] if stubs else []
        cmd = [CC, src, glob, jsonc] + extra + inc + ["-D_GNU_SOURCE", "-o", exe]
        res = subprocess.run(cmd, capture_output=True, text=True)
        if res.returncode == 0:
            break
        missing = sorted(set(re.findall(r"undefined reference to [`']([A-Za-z_][A-Za-z0-9_]*)'", res.stderr)))
        missing = [m for m in missing if m not in stubs and not m.startswith(("regex_", "antr_"))]
        if not missing:
            print("cannot link:\n" + res.stderr[-1000:], file=sys.stderr)
            return 2
        stubs += missing
        with open(stub, "w", encoding="utf-8", newline="\n") as fh:
            fh.write("\n".join(f"void *{m}(void) {{ return 0; }}" for m in stubs))

    payload = [PART_CASES, CONTENT_CASES, PARTS_CASES]
    py = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps(payload), capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-800:], file=sys.stderr)
        return 2
    want = json.loads(py.stdout)

    casefile = os.path.join(bindir, "ccv_in.json")
    with open(casefile, "w", encoding="utf-8", newline="") as fh:
        fh.write(json.dumps(payload))
    out = subprocess.run([exe, casefile], capture_output=True).stdout.decode("utf-8", "replace").strip()
    try:
        got = json.loads(out) if out else None
    except json.JSONDecodeError:
        got = out

    bad = 0
    for k, label in enumerate(("part", "content list", "tool parts")):
        for i in range(len(payload[k])):
            g = got[k][i] if isinstance(got, list) and len(got) > k else "<missing>"
            w = want[k][i]
            if g != w:
                bad += 1
                print(f"MISMATCH [{label} {i}]:\n  C ={json.dumps(g)[:300]}\n  PY={json.dumps(w)[:300]}")
    total = sum(len(p) for p in payload)
    print(f"content-convert parity: {total} cases across 3 functions, {bad} mismatches")
    return 1 if bad else 0


if __name__ == "__main__":
    raise SystemExit(main())
