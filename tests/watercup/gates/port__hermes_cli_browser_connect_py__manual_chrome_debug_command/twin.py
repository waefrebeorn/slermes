"""twin for hermes_cli/browser_connect.py:manual_chrome_debug_command.

The cup is an explicit canonical line -- "p=<port>;sys=<system>;r=<result>" -- rather than
str(result) alone. Two reasons, both learned the hard way here:

  * None and "" are different answers and must render differently (str(None) == "None" but a
    valstr of "" hashed to the same cup as a missing value in an earlier pass, so four distinct
    non-answers collapsed into one);
  * the reference returns an absolute path built from the Hermes home, which is an ENVIRONMENT
    fact, not behaviour; both sides normalise it to <HOME>.

Fixtures are JSON objects keyed by parameter name, which TwinBase binds directly.
"""
import json
import sys

from watercup_twin_runtime import TwinBase


def _live_home():
    try:
        return str(sys.modules["hermes_constants"].get_hermes_home())
    except Exception:
        return ""


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/browser_connect.py"
    PY_FN = "manual_chrome_debug_command"
    C_FN = "bcd_manual_chrome_debug_command"
    # TwinBase renders None as "" unless this is set (watercup_twin_runtime.trace:391). Here None is a
    # REAL answer ("no browser installed"), distinct from an empty command, so the twin renders it.
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        obj = json.loads(inp)
        port = obj.get("port", 9222)
        system = obj.get("system") or ""
        self._cur = (int(port), system)
        return self._fn(self._cur[0], self._cur[1] or None)

    def norm(self, c, result):
        port, system = getattr(self, "_cur", (0, ""))
        text = "<none>" if result is None else str(result)
        home = _live_home()
        if home and home in text:
            text = text.replace(home, "<HOME>")
        c.valstr("p=%d;sys=%s;r=%s" % (port, system, text))


_t = _Twin()
trace = _t.trace
run = _t.run
