<!-- PARITY:AUTO -->
| PORTED  | 21,544 / 50,359 (42.8%) |
| REAL_GAP| 28,773 (57.1%) — no N/A |
|  ├ DA-4 stubs | 212 |
|  └ Genuine gaps | 28,561 |
| PARTIAL | 42 (0.1%) |
| BOOTLEG | 8 |
| **Watercup** | 5,928 PASS / 8,909 (66.5%) · 1239/2354 ported match · INFORMATIVE 1234/1563 · 791 placeholder-only gates are not evidence · 971/5187 gap mismatch |
**Phase (v673):** PORT phase

**Upstream sync:** 0 ahead / 0 behind (last merge no upstream remote configured (origin only))

_Generated 2026-12-14T09:49:22Z from live scanner + watercup oracle — do not edit by hand._
<!-- /PARITY:AUTO -->

# Python → C11 feature map

Rules that have no direct C equivalent, discovered by measurement against the LIVE reference.
Each rule names the C construct that reproduces it. Add a rule the moment a gate teaches it.

## YAML (ruamel, `version=(1,1)`, via `hermes_yaml`)

| Python / YAML | C rule |
|---|---|
| `y`, `Y`, `yes`, `on` (bare) | BOOLEAN true — `yres_bool` |
| `n`, `N`, `no`, `off` | BOOLEAN false |
| `'true'`, `"96000"` (quoted) | STRING, always — `yaml_entry_t.quoted` |
| `007` | int 7 (octal) |
| `08` | STRING `"08"` (invalid octal is not a number) |
| `0x1f`, `0b101` | int |
| `1_000` | int 1000 |
| `1:30` | int 90 (sexagesimal) |
| `0o17` | STRING |
| `1e3` | float |
| bare scalar document (`hello`) | the string itself, not an empty mapping |
| UTF-8 BOM | skipped (`utf-8-sig`) |
| unclosed `[` with no continuation | `ScannerError` |
| `key: {a: 1}` | flow mapping, filled by parse_flow; block parser must NOT re-read a submap |

## Values and calls

| Python | C rule |
|---|---|
| `x or default` | truthiness of the actual type: `""`, `0`, `0.0`, `None`, `[]`, `{}` are falsy |
| `type(x) is int` | bool is NOT an int in a YAML/py-context check — `bool`/`float`/`str` must be excluded |
| `str(x).strip()` | strip spaces AND tabs, both ends; `distribution_owned` also strips `/` |
| dict insertion order | irrelevant for cups: canonicalise by sorted key TEXT on both sides |
| `None` vs missing key | distinguish: `W6_CP_MISSING`-style sentinel, never conflate with 0/"" |
| an exception | the reference raises → C returns an error sentinel and the twin reports `"error"` |
| `int` vs `float` | libjson has ONE number type; a port must not claim the distinction (documented limit) |
| `sorted(d)` with mixed bool/str keys | sort by canonical key TEXT; `json.dumps(sort_keys=True)` raises |
| `path = dir / "x.yaml"` | `snprintf("%s/x.yaml", dir)`; never assume `/` semantics on Windows |

## Time / TTL

| Python | C rule |
|---|---|
| module-level constant (`_TTL = 30.0`) | mutable global + `set_ttl` seam, or the `<= 0` branch is unreachable |
| `time.monotonic()` | `g_clock_ns` seam; a `static const` TTL makes the expiry test untestable |
| age `>=` ttl | expiry is INCLUSIVE; the entry is DELETED, and the cup must show the size change |
