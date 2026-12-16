"""agent/oneshot.py — slermes port of the oneshot helpers (C PoP in src/agent/oneshot.c).

C contract (src/agent/oneshot.c):
  render_template(arg): arg = "name\\tresult"; empty/no-tab -> print "0" return 1;
                        else print result (text after tab) return 0.
  run_oneshot(arg):     arg = "state\\tresult"; empty -> print "" return 1;
                        state == "empty" -> stderr msg return 1;
                        else print result (text after tab or "") return 0.
"""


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