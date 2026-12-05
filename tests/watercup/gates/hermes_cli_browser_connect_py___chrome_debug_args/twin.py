"""twin for hermes_cli_browser_connect_py___chrome_debug_args.

The cup is an explicit canonical line built the same way on both sides; the reference answers a
list/bool/int whose str() alone loses the input that produced it.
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
    PY_FN = "_chrome_debug_args"

    def call(self, inp, inputs, idx=0):
        self._arg = inp
        return self._fn(_coerce(inp))

    def norm(self, c, result):
        port = self._arg
        text = repr(result)
        home = _live_home()
        if home:
            # The repr doubles backslashes, so the raw home never matches inside it.
            text = text.replace(home.replace("\\", "\\\\"), "<HOME>").replace(home, "<HOME>")
        c.valstr("p=%s;args=%s" % (port, text))


def _coerce(v):
    try:
        return int(v)
    except (TypeError, ValueError):
        return v


_t = _Twin()
trace = _t.trace
run = _t.run
