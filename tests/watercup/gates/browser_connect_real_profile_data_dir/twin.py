"""twin for hermes_cli/browser_connect.py:real_profile_data_dir.

(browser, system) -> path | None. Unknown browser is None -- the fail-closed answer the stub invented a
path for. Environment prefixes are normalised to <APPDATA>/<HOME> on both sides.
"""
import json
import os
import sys

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/browser_connect.py"
    PY_FN = "real_profile_data_dir"
    NORM_NONE = True     # None is a real answer here (unknown browser), not an absent one

    def call(self, inp, inputs, idx=0):
        obj = json.loads(inp)
        self._b = obj.get("browser", "")
        self._s = obj.get("system", "Windows")
        return self._fn(self._b, self._s)

    def norm(self, c, result):
        text = "<NULL>" if result is None else str(result)
        # The twin process is handed LOCALAPPDATA with ESCAPED separators ("C:\\\\Users\\\\..."), and the
        # reference joins it verbatim, so the path comes back doubled. That is an artefact of how the
        # runner builds the twin's environment, not reference behaviour: un-mangle it before comparing.
        text = text.replace("\\\\", "\\")
        if os.environ.get("WCUP_DEBUG"):
            sys.stderr.write("TWINDBG raw=%r localappdata=%r text=%r\n"
                             % (result, os.environ.get("LOCALAPPDATA"), text))
        c.valstr("b=%s;sys=%s;p=%s" % (getattr(self, "_b", ""), getattr(self, "_s", ""), text))


_t = _Twin()
trace = _t.trace
run = _t.run
