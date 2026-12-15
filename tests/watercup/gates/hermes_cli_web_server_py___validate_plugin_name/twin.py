"""twin for hermes_cli/web_server.py:_validate_plugin_name.

The live function raises HTTPException(400) for an invalid name; the C port
returns false. The twin maps that raise to false so the cup compares the
validity decision, not an exception string.
"""
import os
import sys

from watercup_twin_runtime import TwinBase

QUARRY = os.environ.get("HERMES_PY", r"C:\Users\eman5\hermes-agent")
_NS = None


def _load():
    global _NS
    if _NS is None:
        if QUARRY not in sys.path:
            sys.path.insert(0, QUARRY)
        from hermes_cli.web_routers import dashboard_ui as m
        _NS = m
    return _NS


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/dashboard_ui.py"
    PY_FN = "_validate_plugin_name"
    C_FN = "web_validate_plugin_name"

    def call(self, inp, inputs, idx=0):
        from fastapi.exceptions import HTTPException
        try:
            return _load()._validate_plugin_name(inp)
        except HTTPException as e:
            if e.status_code == 400:
                return False
            raise

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
