"""twin for hermes_cli/input_sanitize.py::collapse_repeated_input_artifacts.

OBSERVABLE = the returned text as a JSON string, for an explicit min_repeats taken from the fixture.
The old twin mirrored a traced C branch ladder and its corpus had no "~[[e" artifact in it at all.
"""
import json as _json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/input_sanitize.py"
    PY_FN = "collapse_repeated_input_artifacts"
    C_FN = "input_sanitize_collapse_repeated_input_artifacts"

    def call(self, inp, inputs, idx=0):
        text, minr = "", 4
        if isinstance(inp, str) and inp.startswith("{"):
            try:
                obj = _json.loads(inp)
                text = obj.get("text", "")
                minr = int(obj.get("min", 4))
            except Exception:
                text = inp
        else:
            text = "" if inp in (None, "NULL") else str(inp)
        return _json.dumps(self._fn(text, minr), ensure_ascii=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else '""')


_t = _Twin()
trace = _t.trace
run = _t.run
