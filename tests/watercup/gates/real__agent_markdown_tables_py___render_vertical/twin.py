"""twin for agent/markdown_tables.py::_render_vertical.

OBSERVABLE = the rendered lines as compact JSON. The fixture is a JSON object {"rows": [...], "ncols": N,
"width": W}; ncols and available_width are explicit parameters of the reference, so the fixture must carry
them (the old gate passed only the rows, as a string, and the C was a printf fake that echoed its input).
"""
import json as _json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/markdown_tables.py"
    PY_FN = "_render_vertical"
    C_FN = "mdt_render_vertical"

    def call(self, inp, inputs, idx=0):
        try:
            fx = _json.loads(inp) if isinstance(inp, str) else inp
        except Exception:
            fx = {}
        rows = fx.get("rows") or []
        ncols = int(fx.get("ncols") or 0)
        width = int(fx.get("width") or 0)
        return _json.dumps(self._fn(rows, ncols, width))  # json_dumps_default uses ", " separators

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else "[]")


_t = _Twin()
trace = _t.trace
run = _t.run
