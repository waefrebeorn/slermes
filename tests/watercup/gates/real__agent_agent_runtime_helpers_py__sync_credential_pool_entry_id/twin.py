'''twin for batch187:sync_credential_pool_entry_id.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/agent_runtime_helpers.py'
    PY_FN = 'sync_credential_pool_entry_id'
    C_FN = 'cc187_sync_entry_id_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy
        _pool = None
        if fx.get('has_pool'):
            def _eid(key):
                if fx.get('pool_raises'):
                    raise RuntimeError('boom')
                return _copy.deepcopy(fx.get('entry_id'))
            _pool = _types.SimpleNamespace(entry_id_for_api_key=_eid)
        _agent = _types.SimpleNamespace(_credential_pool=_pool, api_key=_copy.deepcopy(fx.get('api_key')))
        mod.sync_credential_pool_entry_id(_agent)
        _v = _agent._credential_pool_entry_id
        return 'None' if _v is None else str(_v)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
