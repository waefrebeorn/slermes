#!/usr/bin/env python3
"""Oracle for the agent/display.py C port (tests/t_port_display.c).

Reads the harness JSONL on stdin and grades every row against the REAL
reference functions imported from C:/Users/eman5/hermes-agent/agent/display.py.
Prints one final line:  ORACLE display: <N> cases, <M> mismatches
Exits 1 when M > 0.  Mismatch detail goes to stderr.
"""

import json
import sys
from typing import Any

REF = os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent")
if REF not in sys.path:
    sys.path.insert(0, REF)

import agent.display as D  # noqa: E402
import os


def _json(s: str) -> Any:
    return json.loads(s)


def _arr(values) -> str:
    """C-side JSON array rendered as text (hex_rgb / delegate_task_goals)."""
    return json.dumps(list(values), ensure_ascii=False, separators=(",", ":"))


def _rgb_string(r: int, g: int, b: int) -> str:
    return "[%d,%d,%d]" % (r, g, b)


def _scan_string(rows) -> str:
    return json.dumps(
        [[i, ch, bool(q)] for (i, ch, q) in rows],
        ensure_ascii=False,
        separators=(",", ":"),
    )


def _set_preview_cap(n: int) -> None:
    D._tool_preview_max_len = int(n)


def expect(row: dict):
    """Return the reference answer for one harness row."""
    fn = row["fn"]

    # ── pure string helpers ────────────────────────────────────────────────
    if fn == "oneline":
        return D._oneline(row["arg"])
    if fn == "tail":
        return D._tail_trunc(row["arg"], row["lim"])
    if fn == "clip":
        return D._clip(row["arg"], row["n"])

    # ── shell summarisation ───────────────────────────────────────────────
    if fn == "words":
        return D._split_shell_words(row["arg"])
    if fn == "pipetail":
        return D._strip_shell_pipe_tail(row["arg"])
    if fn == "compound":
        return D._split_shell_compound(row["arg"])
    if fn == "head":
        return D._shell_head_word(row["arg"])
    if fn == "clean":
        return D._clean_shell_segment(row["arg"])
    if fn == "echo":
        return int(D._is_shell_boundary_echo(row["arg"]))
    if fn == "summary":
        # Reference resolves the "+N command(s)" template from the i18n catalog
        # (en.yaml: display.preview.shell_plus_{one,many}); the harness passes the
        # same two templates explicitly, so the call is equivalent.
        return D.summarize_shell_command(row["arg"])

    # ── colour / url / scan helpers ───────────────────────────────────────
    if fn == "http_url":
        return D._http_url(row["arg"])
    if fn == "hex_rgb":
        return _rgb_string(*D._hex_rgb(row["arg"]))
    if fn == "fg":
        return D._fg(row["r"], row["g"], row["b"])
    if fn == "tinted_bg":
        return D._tinted_bg((row["r"], row["g"], row["b"]), row["dominant"])
    if fn == "scan_quoted":
        return _scan_string(D._scan_quoted(row["arg"]))

    # ── JSON-argument previews ────────────────────────────────────────────
    if fn == "verbose_tool_args_text":
        return D.verbose_tool_args_text(_json(row["arg"]), row["max_len"], bool(row["code_block"]))
    if fn == "delegate_task_goals":
        return _arr(D._delegate_task_goals(_json(row["arg"]), per_goal_len=row["per_goal_len"]))
    if fn == "delegate_action_preview":
        return D._delegate_action_preview(_json(row["arg"]))
    if fn == "preview_browser_exec":
        return D._preview_browser_exec(_json(row["arg"]), row["max_len"])
    if fn == "preview_delegate_task":
        return D._preview_delegate_task(_json(row["arg"]), row["max_len"])
    if fn == "preview_process_manage":
        return D._preview_process_manage(_json(row["arg"]), row["max_len"])
    if fn == "preview_todo_list":
        return D._preview_todo_list(_json(row["arg"]), row["max_len"])
    if fn == "preview_read_file":
        return D._preview_read_file(_json(row["arg"]), row["max_len"])
    if fn == "preview_memory":
        return D._preview_memory(_json(row["arg"]), row["max_len"])
    if fn == "preview_send_message":
        return D._preview_send_message(_json(row["arg"]), row["max_len"])
    if fn == "preview_skill_view":
        return D._preview_skill_view(_json(row["arg"]), row["max_len"])
    if fn == "preview_clarify":
        return D._preview_clarify(_json(row["arg"]), row["max_len"])
    if fn == "primary_arg_preview":
        return D._primary_arg_preview(row["tool"], _json(row["arg"]), row["max_len"])

    # ── verbs / labels / failure classification ───────────────────────────
    if fn == "tool_verb":
        return D._tool_verb(row["arg"])
    if fn == "bridge_generating_phrase":
        D.set_friendly_tool_labels(bool(row["friendly"]))
        try:
            return D.bridge_generating_phrase(row["arg"])
        finally:
            D.set_friendly_tool_labels(True)
    if fn == "degraded_suffix":
        return D._degraded_suffix(_json(row["arg"]))
    if fn == "is_neutral_failure":
        # Reference accepts the raw result string and parses it itself.
        return bool(D.is_neutral_failure(row["tool"], row["arg"]))
    if fn == "domain":
        return D._domain(row["arg"])

    # ── cute helpers (reference reads the module-level preview cap) ───────
    if fn == "cute_trunc":
        _set_preview_cap(row["limit"])
        try:
            return D._cute_trunc(row["arg"])
        finally:
            _set_preview_cap(0)
    if fn == "cute_path":
        _set_preview_cap(row["limit"])
        try:
            return D._cute_path(row["arg"])
        finally:
            _set_preview_cap(0)

    raise KeyError(fn)


def brief(row: dict) -> str:
    parts = []
    for k, v in row.items():
        if k in ("out", "fn"):
            continue
        parts.append(f"{k}={v!r}")
    return ", ".join(parts)


def main() -> int:
    cases = 0
    mismatches = 0
    for lineno, line in enumerate(sys.stdin, 1):
        line = line.strip()
        if not line:
            continue
        try:
            row = json.loads(line)
        except json.JSONDecodeError as exc:
            print(f"line {lineno}: bad JSON: {exc}", file=sys.stderr)
            mismatches += 1
            cases += 1
            continue
        cases += 1
        try:
            want = expect(row)
        except KeyError:
            print(f"line {lineno}: no reference function for fn={row.get('fn')!r}", file=sys.stderr)
            mismatches += 1
            continue
        got = row.get("out")
        if got != want or isinstance(want, bool) != isinstance(got, bool):
            mismatches += 1
            print(
                f"MISMATCH {row.get('fn')}({brief(row)})\n"
                f"    got : {got!r}\n"
                f"    want: {want!r}",
                file=sys.stderr,
            )
    print(f"ORACLE display: {cases} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    sys.exit(main())
