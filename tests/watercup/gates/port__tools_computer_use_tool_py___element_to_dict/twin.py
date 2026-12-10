'''twin for tools/computer_use_tool.py:_element_to_dict.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/computer_use_tool.py"
    PY_FN = "_element_to_dict"
    C_FN = "cut41_element_to_dict_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        import tools.computer_use.tool as _cut
        _orig = getattr(_cut, "_MAX_ELEMENT_LABEL_CHARS", None)
        _orig2 = getattr(_cut, "_bounds_unknown", None)
        if _orig is not None: _cut._MAX_ELEMENT_LABEL_CHARS = fx.get("max_label") or 0
        if _orig2 is not None: _cut._bounds_unknown = lambda b: bool(fx.get("bounds_unknown"))
        try:
            _e = _types.SimpleNamespace(index=fx.get("index") or 0, role=fx.get("role") or "", label=fx.get("label") or "", bounds=tuple(fx.get("bounds")) if fx.get("bounds") is not None else None, app=fx.get("app") or "")
            return _json.dumps(_cut._element_to_dict(_e))
        finally:
            if _orig is not None: _cut._MAX_ELEMENT_LABEL_CHARS = _orig
            if _orig2 is not None: _cut._bounds_unknown = _orig2

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
