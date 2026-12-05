"""twin for hermes_cli/browser_connect.py:real_profile_copy_dir.

(browser) -> <hermes home>/browser-profile/<browser>. The home prefix is an environment fact (runner
sandbox vs port home), so both sides normalise it to <HOME>.
"""
import sys

from watercup_twin_runtime import TwinBase


def _live_home():
    try:
        return str(sys.modules["hermes_constants"].get_hermes_home())
    except Exception:
        return ""


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/browser_connect.py"
    PY_FN = "real_profile_copy_dir"

    def norm(self, c, result):
        text = str(result)
        home = _live_home()
        if home and home in text:
            text = text.replace(home, "<HOME>")
        c.valstr("b=%s;dir=%s" % (getattr(self, "_arg", ""), text))

    def call(self, inp, inputs, idx=0):
        self._arg = inp
        return self._fn(inp)


_t = _Twin()
trace = _t.trace
run = _t.run
