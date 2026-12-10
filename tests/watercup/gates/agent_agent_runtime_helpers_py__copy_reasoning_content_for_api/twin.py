'''twin for agent/agent_runtime_helpers.py:copy_reasoning_content_for_api.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/agent_runtime_helpers.py'
    PY_FN = 'copy_reasoning_content_for_api'
    C_FN = 'ar49_copy_reasoning_content_for_api_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        import types as _types
        import agent.message_sanitization as _ms
        _seen = []
        _o = getattr(_ms, "apply_reasoning_content_policy", None)
        if _o is not None:
            _ms.apply_reasoning_content_policy = lambda s, a, *r: _seen.append((s, a, r))
        agent = _types.SimpleNamespace(_reasoning_replay_route=lambda: tuple(fx.get("route") or []))
        try:
            mod.copy_reasoning_content_for_api(agent, fx.get("source") or {}, fx.get("api") or {})
        finally:
            if _o is not None:
                _ms.apply_reasoning_content_policy = _o
        s, a, r = _seen[0]
        return _json.dumps(s, sort_keys=True) + "|" + _json.dumps(a, sort_keys=True) + "|" + ",".join(str(x) for x in r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
