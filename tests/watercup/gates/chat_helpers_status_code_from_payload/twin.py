"""twin for agent/chat_completion_helpers.py:_status_code_from_payload."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/chat_completion_helpers.py"
    PY_FN = "_status_code_from_payload"
    C_FN = "cch_status_code_from_payload"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.chat_completion_helpers")
        r = mod._status_code_from_payload(fx.get("payload"))
        return str(r) if r is not None else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
