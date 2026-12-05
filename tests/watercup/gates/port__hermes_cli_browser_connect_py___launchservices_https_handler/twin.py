"""twin for hermes_cli/browser_connect.py:_launchservices_https_handler.

Pure parser: (dump: str) -> str | None. None is a real answer ("no https handler registered"), so the
twin renders it explicitly and both sides use <none>.
"""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/browser_connect.py"
    PY_FN = "_launchservices_https_handler"
    NORM_NONE = True

    def norm(self, c, result):
        c.valstr("<none>" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
