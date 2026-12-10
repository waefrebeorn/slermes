'''twin for tools/computer_use_tool.py:_format_elements.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/computer_use_tool.py"
    PY_FN = "_format_elements"
    C_FN = "cut41_format_elements_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        import tools.computer_use.tool as _cut
        _orig = getattr(_cut, "_bounds_unknown", None)
        if _orig is not None:
            _cut._bounds_unknown = lambda b: getattr(b, "__dict__", {}).get("_unknown", False) if isinstance(b, dict) else False
        def _mk(e):
            _b = e.get("bounds")
            if e.get("bounds_unknown"):
                _b = {"_unknown": True}
            return _types.SimpleNamespace(index=e.get("index") or 0, role=e.get("role") or "", label=e.get("label") or "", bounds=_b, app=e.get("app") or "")
        try:
            _orig2 = getattr(_cut, "_bounds_unknown", None)
            if _orig2 is not None:
                _cut._bounds_unknown = lambda b: isinstance(b, dict)
            return "\n".join(_cut._format_elements([_mk(e) for e in (fx.get("elements") or [])], fx.get("max_lines") if isinstance(fx.get("max_lines"), int) else 40))
        finally:
            if _orig is not None:
                _cut._bounds_unknown = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
