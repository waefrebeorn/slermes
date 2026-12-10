'''twin for tools/delegate_tool.py:_summarize_tool_arguments.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/subagents/results.py"
    PY_FN = "_summarize_tool_arguments"
    C_FN = "dt41_summarize_tool_arguments_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import agent.subagents.results as _dt
        _orig = getattr(_dt, "_input_summary", None)
        def _fake(keys, parsed, force = False):
            return fx.get("summary") if keys else fx.get("empty_summary")
        if _orig is not None:
            _dt._input_summary = _fake
        try:
            return _json.dumps(_dt._summarize_tool_arguments(fx.get("arguments")), sort_keys=True)
        finally:
            if _orig is not None:
                _dt._input_summary = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
