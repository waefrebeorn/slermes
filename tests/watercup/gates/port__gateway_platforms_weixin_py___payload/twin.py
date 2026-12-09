'''twin for agent/compaction_events.py:_payload.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/compaction_events.py"
    PY_FN = "_payload"
    C_FN = "ce_payload_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.compaction_events")
        return _json.dumps(mod._payload(**(fx.get("values") or {})))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
