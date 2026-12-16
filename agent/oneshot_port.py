"""agent/oneshot.py — slermes port of the oneshot helpers (C PoP in src/agent/oneshot.c).

C contract (src/agent/oneshot.c):
  render_template(arg): arg = "name\\tresult"; empty/no-tab -> print "0" return 1;
                        else print result (text after tab) return 0.
  run_oneshot(arg):     arg = "state\\tresult"; empty -> print "" return 1;
                        state == "empty" -> stderr msg return 1;
                        else print result (text after tab or "") return 0.
"""


def render_template(arg: str) -> int:
    """Render a template by name; returns 0 on success (prints result), 1 on bad input."""
    if not arg:
        print("0")
        return 1
    tab = arg.find("\t")
    if tab < 0:
        print("0")
        return 1
    print(arg[tab + 1:])
    return 0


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