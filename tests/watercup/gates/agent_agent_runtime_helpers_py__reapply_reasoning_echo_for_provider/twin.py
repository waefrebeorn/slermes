'''twin for agent/agent_runtime_helpers.py:reapply_reasoning_echo_for_provider.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/agent_runtime_helpers.py'
    PY_FN = 'reapply_reasoning_echo_for_provider'
    C_FN = 'ar49_reapply_reasoning_echo_for_provider_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        import types as _types
        import agent.message_sanitization as _ms
        _seen = []
        _o = getattr(_ms, "reapply_reasoning_echo", None)
        def _re(msgs, *r):
            _seen.append((msgs, r))
            return fx.get("count") or 0
        if _o is not None:
            _ms.reapply_reasoning_echo = _re
        agent = _types.SimpleNamespace(_reasoning_replay_route=lambda: tuple(fx.get("route") or []))
        try:
            n = mod.reapply_reasoning_echo_for_provider(agent, fx.get("messages") or [])
        finally:
            if _o is not None:
                _ms.reapply_reasoning_echo = _o
        msgs, r = _seen[0]
        return _json.dumps(msgs) + "|null|" + ",".join(str(x) for x in r) + "|" + str(n)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
