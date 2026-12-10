'''twin for hermes_cli/web_server.py:_parent_start_markers_match.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_parent_start_markers_match"
    C_FN = "wsl39_parent_markers_match_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.web_server_lifecycle as _lc
        return "true" if _lc._parent_start_markers_match(fx.get("actual") or "", fx.get("expected") or "") else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
