'''twin for tools/computer_use_tool.py:_summarize_action.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/computer_use_tool.py"
    PY_FN = "_summarize_action"
    C_FN = "cut41_summarize_action_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        import tools.computer_use.tool as _cut
        _orig = getattr(_cut, "_ACTIONS", None)
        if _orig is not None:
            _cut._ACTIONS = {}
        try:
            return _cut._summarize_action(fx.get("action") or "", {"delivery_mode": fx.get("delivery_mode")})
        finally:
            if _orig is not None:
                _cut._ACTIONS = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
