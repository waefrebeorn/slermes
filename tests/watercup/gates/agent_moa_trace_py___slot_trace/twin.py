"""twin for agent/moa_trace.py:_slot_trace."""
import types as _types

from watercup_twin_runtime import TwinBase

def _acct(mod, fx):
    a = fx.get("acct") or {}
    o = _types.SimpleNamespace()
    sa = object.__setattr__
    for f in ("model", "provider", "temperature", "messages", "output",
              "cost_usd", "cost_status", "cost_source"):
        sa(o, f, a.get(f))
    u = a.get("usage")
    if u is not None:
        uu = _types.SimpleNamespace()
        for f in ("input_tokens", "output_tokens", "cache_read_tokens",
                  "cache_write_tokens", "reasoning_tokens"):
            setattr(uu, f, (u or {}).get(f, 0))
        sa(o, "usage", uu)
    else:
        sa(o, "usage", None)
    return o


class _Twin(TwinBase):
    PY_MODULE = "agent/moa_trace.py"
    PY_FN = "_slot_trace"
    C_FN = "mt_slot_trace_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.moa_trace")
        return _json.dumps(mod._slot_trace(_acct(mod, fx), fx.get("label") or ""))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
