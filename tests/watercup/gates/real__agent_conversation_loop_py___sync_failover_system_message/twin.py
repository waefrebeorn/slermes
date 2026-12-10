'''twin for batch144:_sync_failover_system_message.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_sync_failover_system_message'
    C_FN = 'cc144_sync_failover_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        import json as _j
        _agent = _types.SimpleNamespace(_cached_system_prompt=fx.get('cached'), ephemeral_system_prompt=fx.get('ephemeral'))
        _msgs = _copy.deepcopy(fx.get('api_messages') or [])
        _r = mod._sync_failover_system_message(_agent, _msgs, fx.get('active'))
        return f"{_r}|{_j.dumps(_msgs, sort_keys=True)}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
