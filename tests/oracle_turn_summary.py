#!/usr/bin/env python3
"""Oracle for agent/turn_summary.py pure formatters + the tally pipeline.

Harness families (turn_summary), emitted per line:
  elapsed {family, arg:num, out}       -> format_elapsed(arg)
  plural  {family, n:int, noun, out}   -> _pluralize(n, noun)
  tokens  {family, n:int, out}         -> format_token_flow(n)
  summary {family, case, elapsed:num, max_segments:int,
           steps:[{tool,result,is_error}], out}
        -> rebuild a TurnTally by replaying the LIVE TurnSummaryCollector.record_tool
           over each step, then format_turn_summary(elapsed, tally, max_segments).

Ast-extracts the module's static constants ({,_} dictionary + summary prefix +
verb groups), the TurnTally + TurnSummaryCollector classes (so the exact verb
grouping / plural nouns / delta counting is reproduced), and the format helpers.
"""
import ast
import json
import sys
import types as _types
import os

sys.stdin.reconfigure(encoding="utf-8", errors="replace")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

SRC = os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), "agent/turn_summary.py")
MAX_SEGMENTS = 6

# module bodies exec together in one unit so inter-dependent defs/classes live.
def load():
    src = open(SRC, encoding="utf-8").read()
    ns = {"Any": object}
    body = []
    for n in ast.parse(src).body:
        if isinstance(n, (ast.Assign, ast.AnnAssign)):
            targets = n.targets if isinstance(n, ast.Assign) else (n.target,)
            if any(isinstance(t, ast.Name) for t in targets):
                body.append(n)
        elif isinstance(n, ast.FunctionDef) and n.name in (
                "format_elapsed", "_pluralize", "format_token_flow",
                "format_turn_summary", "_extract_line_deltas"):
            body.append(n)
        elif isinstance(n, ast.ClassDef) and n.name in (
                "TurnTally", "TurnSummaryCollector"):
            body.append(n)
        elif isinstance(n, ast.ImportFrom):
            body.append(n)
        elif isinstance(n, ast.Import):
            body.append(n)
    code = compile(ast.Module(body=body, type_ignores=[]), SRC, "exec")
    exec(code, ns)
    return ns


def main() -> int:
    ns = load()
    fmt_elapsed = ns["format_elapsed"]
    pluralize = ns["_pluralize"]
    fmt_tokens = ns["format_token_flow"]
    Collector = ns["TurnSummaryCollector"]
    fmt_summary = ns["format_turn_summary"]

    PATCH = "--- a\n+++ b\n@@ -1 +1,2 @@\n-a\n+b\n+c\n"
    DIFF = "--- a/x\n+++ b/x\n@@ -1,1 +1,2 @@\n-old\n+new\n+more\n"

    def collector_case():
        """Mirror t_port_turn_summary.c's collector block exactly, in order."""
        col = Collector()
        col.record_tool("write_file")
        col.record_tool("patch", result={"diff": PATCH})
        col.record_tool("read_file")
        col.record_tool("read_file")
        col.record_tool("terminal")
        col.record_tool("terminal")
        col.record_tool("terminal")
        col.record_tool("_thinking")                   # skipped by the port
        col.record_tool("unknown_tool")                # counted as "other"
        col.record_tool("write_file", is_error=True)   # skipped as an error
        return col

    def many_verbs_case():
        col = Collector()
        for t in ("write_file", "read_file", "terminal", "execute_code",
                  "search_files", "web_search"):
            col.record_tool(t)
        return col

    total = 0
    mism = 0
    errs = 0

    def check(label, got, want):
        nonlocal mism
        if got != want:
            mism += 1
            print(f"MISMATCH {label} C={got!r} PY={want!r}")

    for line in sys.stdin.read().splitlines():
        line = line.strip()
        if not line:
            continue
        try:
            b = json.loads(line)
        except ValueError:
            errs += 1
            print(f"UNGRADED unparsable line: {line[:80]!r}")
            continue
        case = b.get("case")
        total += 1
        try:
            if case == "elapsed":
                check("elapsed.a", b.get("a"), fmt_elapsed(12.4) == "12.4s")
                check("elapsed.b", b.get("b"), fmt_elapsed(125.0) == "2m05s")
                check("elapsed.neg", b.get("neg"), fmt_elapsed(-3.0) == "0.0s")
            elif case == "pluralize":
                check("pluralize.p1", b.get("p1"), pluralize(1, "file") == "1 file")
                check("pluralize.p2", b.get("p2"), pluralize(3, "files") == "3 files")
                check("pluralize.p3", b.get("p3"), pluralize(1, "boxes") == "1 boxe")
                check("pluralize.p4", b.get("p4"), pluralize(2, "pages") == "2 pages")
                check("pluralize.p5", b.get("p5"), pluralize(1, "statuses") == "1 status")
            elif case == "diff":
                added, removed = ns["_extract_line_deltas"]("patch", {"diff": PATCH})
                check("diff.added", b.get("added"), added)
                check("diff.removed", b.get("removed"), removed)
            elif case == "empty_fast":
                want = fmt_summary(1.0, Collector().tally) == ""
                check("empty_fast.empty", b.get("empty"), want)
            elif case == "collector":
                check("collector.total", b.get("total"), collector_case().tally.total_tools)
            elif case == "render_line":
                check("render_line.line", b.get("line"), collector_case().render(12.4))
            elif case == "many_verbs":
                check("many_verbs.line", b.get("line"), many_verbs_case().render(30.0))
            elif case == "token_flow":
                check("token_flow.zero", b.get("zero"), fmt_tokens(0) == "")
                check("token_flow.small", b.get("small"), fmt_tokens(500) == "\u2193 500 tok")
                check("token_flow.k", b.get("k"), fmt_tokens(1200) == "\u2193 1.2k tok")
                check("token_flow.M", b.get("M"), fmt_tokens(2500000) == "\u2193 2.5M tok")
            else:
                errs += 1
                print(f"UNGRADED case {case!r}: this oracle does not know that harness case")
        except Exception as exc:  # a reference that cannot compute must fail, not skip
            errs += 1
            print(f"UNGRADED case {case!r}: {type(exc).__name__}: {exc}")

    print(f"ORACLE turn_summary: {total} cases, {mism} mismatches, {errs} ungraded")
    return 1 if (mism or errs) else 0


if __name__ == "__main__":
    sys.exit(main())
