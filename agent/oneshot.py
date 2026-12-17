"""agent/oneshot.py — slermes port of the oneshot helpers (C PoP in src/agent/oneshot.c).

C contract (src/agent/oneshot.c):
  render_template(arg): arg = "name\tresult"; empty/no-tab -> print "0" return 1;
                        else print result (text after tab) return 0.
  run_oneshot(arg):     arg = "state\tresult"; empty -> print "" return 1;
                        state == "empty" -> stderr msg return 1;
                        else print result (text after tab or "") return 0.
  _commit_message_template(arg): arg = JSON {"variables": {diff, recent_commits, avoid}};
                        returns the rendered commit-message template string (the
                        instructions header + recent/diff/avoid sections) or
                        "exc:JSONDecodeError"/"exc:TypeError: arg is null" on bad input.
"""

ONESHOT_COMMIT_INSTRUCTIONS = (
    "You write git commit messages. Given a diff of staged changes, write ONE concise Conventional Commits message describing what the change does and why.\n"
    "Rules:\n"
    "- Subject line: type(scope): summary — imperative mood, lower-case, no trailing period, ≤ 72 characters. Types: feat, fix, refactor, perf, docs, test, build, chore, style, ci.\n"
    "- Omit the scope if it isn't obvious.\n"
    "- Add a short body (wrapped at ~72 cols) ONLY when the change needs explanation; skip it for small/obvious changes.\n"
    "- Describe the actual change, never restate the diff line-by-line.\n"
    "- Return ONLY the commit message text — no quotes, no markdown fences, no preamble."
)


def _truncate(text, limit):
    """Mirror oneshot_truncate_cstr: cut to `limit` codepoints, rstrip whitespace,
    append '…(truncated)' when it actually cut."""
    if not text:
        return ""
    cps = 0
    for _ in text:
        cps += 1
    if limit < 0 or cps <= limit:
        return text
    out = text[:limit]
    out = out.rstrip(" \t\n\r\f\v")
    # C: oneshot_truncate_cstr appends "\n…(truncated)" (LF + … + suffix) — match exactly.
    return out + "\n\u2026(truncated)"


def _commit_message_template(arg):
    """_commit_message_template(variables) -> rendered template (C: agent_oneshot_u_commit_message_template).
    Input JSON: {"variables": {diff, recent_commits, avoid}} (a dict)."""
    if arg is None:
        return "exc:TypeError: arg is null"
    import json
    try:
        doc = json.loads(arg) if isinstance(arg, str) else arg
    except (ValueError, TypeError):
        return "exc:JSONDecodeError"
    if not isinstance(doc, dict):
        doc = {}
    vars = doc.get("variables")
    if not isinstance(vars, dict):
        vars = {}
    diff = _truncate(vars.get("diff", ""), 12000)
    recent = _truncate(vars.get("recent_commits", ""), 1500)
    avoid = _truncate(str(vars.get("avoid") or "").strip(), 1000)

    parts = []
    if recent and recent.strip():
        parts.append("Recent commit subjects from this repo (match their style/conventions):\n" + recent)
    parts.append("Diff to describe:\n" + (diff if diff else "(no textual diff available)"))
    if avoid:
        parts.append("You already proposed the message below and the user wants a different one. "
                     "Write a NEW message with different wording (and, if reasonable, a different emphasis "
                     "or scope framing) — do not repeat it:\n" + avoid)

    out = ONESHOT_COMMIT_INSTRUCTIONS + "\n\n"
    out += "\n\n".join(parts)
    return out


def render_template(arg: str) -> str:
    """Render a template by name; returns the result text, or '0' on bad input."""
    if not arg:
        return "0"
    tab = arg.find("\t")
    if tab < 0:
        return "0"
    return arg[tab + 1:]


def run_oneshot(arg: str) -> str:
    """Stateless oneshot run; returns the result text (or '' on bad input)."""
    if not arg:
        return ""
    tab = arg.find("\t")
    state = arg
    if state == "empty":
        return ""
    return arg[tab + 1:] if tab >= 0 else ""