'''twin for tools/delegate_tool.py:_strip_model_hidden_task_fields.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/delegate_task_tool.py"
    PY_FN = "_strip_model_hidden_task_fields"
    C_FN = "dt41_strip_model_hidden_task_fields_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import tools.delegate_task_tool as _dtt
        _orig = getattr(_dtt, "_MODEL_HIDDEN_TASK_FIELDS", None)
        if _orig is not None:
            _dtt._MODEL_HIDDEN_TASK_FIELDS = frozenset(fx.get("hidden") or [])
        try:
            return _json.dumps(_dtt._strip_model_hidden_task_fields(fx.get("tasks")))
        finally:
            if _orig is not None:
                _dtt._MODEL_HIDDEN_TASK_FIELDS = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
