"""agent/oneshot.py — slermes port of the oneshot helpers (C PoP in src/agent/oneshot.c).

C contract (src/agent/oneshot.c):
  render_template(arg): arg = "name\\tresult"; empty/no-tab -> print "0" return 1;
                        else print result (text after tab) return 0.
  run_oneshot(arg):     arg = "state\\tresult"; empty -> print "" return 1;
                        state == "empty" -> stderr msg return 1;
                        else print result (text after tab or "") return 0.
"""


def render_template(arg: str) -> str:
    """Render a template by name from JSON {"name":..., "variables":{...}}.
    Returns "instructions\n\nuser_input" or "exc:KeyError: ..." / "exc:JSONDecodeError" / "exc:TypeError: ...".
    Mirrors src/agent/oneshot.c agent_oneshot_render_template (C11 port).
    """
    import json as _json
    if not arg:
        return "exc:TypeError: arg is null"
    try:
        doc = _json.loads(arg)
    except Exception:
        return "exc:JSONDecodeError"
    if not isinstance(doc, dict):
        return "exc:TypeError: arg is not an object"
    name = doc.get("name", "")
    variables = doc.get("variables") or {}

    def truncate(text, limit):
        text = text or ""
        return text if len(text) <= limit else text[:limit].rstrip() + "\n\u2026(truncated)"

    if name != "commit_message":
        return "exc:KeyError: unknown one-shot template: " + str(name)

    diff = truncate(str(variables.get("diff") or ""), 12000)
    recent = truncate(str(variables.get("recent_commits") or ""), 1500)
    parts = []
    if recent.strip():
        parts.append("Recent commit subjects from this repo (match their style/conventions):\n" + recent)
    parts.append("Diff to describe:\n" + (diff or "(no textual diff available)"))
    avoid = truncate(str(variables.get("avoid") or "").strip(), 1000)
    if avoid:
        parts.append("You already proposed the message below and the user wants a different one. Write a NEW message with different wording (and, if reasonable, a different emphasis or scope framing) \u2014 do not repeat it:\n" + avoid)
    return "You write git commit messages. Given a diff of staged changes, write ONE concise Conventional Commits message describing what the change does and why.\\nRules:\\n- Subject line: type(scope): summary — imperative mood, lower-case, no trailing period, ≤ 72 characters. Types: feat, fix, refactor, perf, docs, test, build, chore, style, ci.\\n- Omit the scope if it isn't obvious.\\n- Add a short body (wrapped at ~72 cols) ONLY when the change needs explanation; skip it for small/obvious changes.\\n- Describe the actual change, never restate the diff line-by-line.\\n- Return ONLY the commit message text — no quotes, no markdown fences, no preamble." + "\n\n" + "\n\n".join(parts)

def run_oneshot(arg: str) -> int:
    """Stateless oneshot run; returns 0 on success (prints result), 1 on bad input."""
    if not arg:
        print("")
        return 1
    tab = arg.find("\t")
    state = arg
    if state == "empty":
        import sys
        print("run_oneshot requires a template or instructions/user_input", file=sys.stderr)
        return 1
    print(arg[tab + 1:] if tab >= 0 else "")
    return 0