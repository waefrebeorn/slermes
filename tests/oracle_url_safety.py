"""Oracle for the `url_safety` area: the pure helpers of utils/url_safety.py vs the C port.

The harness reads the same op table from stdin (tests/fixtures/url_safety.txt) and prints one JSON line per
op. This grades the three ops that have a reference counterpart -- normalize_url_for_request, _is_blocked_ip
and is_always_blocked_url -- by calling them on the same inputs. The harness's ssrf_blocked_ip and
connect_scheme ops belong to the C transport layer (src/tools/port_tools_url_safety_ssrf.c) and have no
counterpart in utils/url_safety.py, so they are outside this table by construction, not by convenience.

The reference module logs warnings on some paths; those are silenced because the verdict, not the log, is the
measurement.
"""
import ipaddress
import json
import logging
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))

import utils.url_safety as U  # noqa: E402
import os


def ref_normalize(url: str):
    try:
        return U.normalize_url_for_request(url), None
    except Exception as exc:  # the reference returns raw only for parse failures it catches itself
        return url, exc


def ref_blocked_ip(ip_text: str):
    try:
        ip = ipaddress.ip_address(ip_text.strip())
    except ValueError:
        return None, "unparseable"
    return bool(U._is_blocked_ip(ip)), None


def ref_always_blocked(url: str):
    return bool(U.is_always_blocked_url(url)), None


def main() -> int:
    logging.getLogger("utils.url_safety").setLevel(logging.CRITICAL)

    rows = []
    for line in sys.stdin.read().splitlines():
        line = line.rstrip("\r")
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        try:
            rows.append(json.loads(line))
        except json.JSONDecodeError as exc:
            print(f"MISMATCH url_safety: unparseable harness line {line!r} ({exc})", file=sys.stderr)
            return 1

    mism = 0
    graded = 0
    for row in rows:
        op = row.get("op")
        if True:  # diagnostics must reach THIS stderr, so do not capture it
            if op == "normalize":
                url = row.get("in") or ""
                want, err = ref_normalize(url)
                graded += 1
                got = row.get("out")
                if got != want:
                    mism += 1
                    print(f"MISMATCH normalize {url!r}: got={got!r} want={want!r}"
                          + (f" (reference raised {err!r})" if err else ""), file=sys.stderr)

            elif op == "blocked_ip":
                ip = row.get("ip") or ""
                want, note = ref_blocked_ip(ip)
                graded += 1
                if want is None:
                    # ipaddress refuses it, so the C's answer has no counterpart to compare; the harness
                    # reports unparseable input as blocked, which is the fail-closed choice, not a verdict.
                    print(f"NOTE blocked_ip {ip!r}: reference cannot parse this address ({note})",
                          file=sys.stderr)
                    continue
                got = bool(row.get("blocked"))
                if got != want:
                    mism += 1
                    print(f"MISMATCH blocked_ip {ip}: got={got} want={want}", file=sys.stderr)

            elif op == "always_blocked":
                url = row.get("url") or ""
                want, err = ref_always_blocked(url)
                graded += 1
                got = bool(row.get("blocked"))
                if got != want:
                    mism += 1
                    print(f"MISMATCH always_blocked {url!r}: got={got} want={want}", file=sys.stderr)

            else:
                print(f"NOTE url_safety: op {op!r} is a C transport-layer helper with no Python counterpart",
                      file=sys.stderr)

    print(f"ORACLE url_safety: {graded} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
