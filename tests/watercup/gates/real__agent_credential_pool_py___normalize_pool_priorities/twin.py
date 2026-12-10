'''twin for batch86:_normalize_pool_priorities.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/credential_pool.py'
    PY_FN = '_normalize_pool_priorities'
    C_FN = 'cp86_normalize_priorities_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _entries = [mod.PooledCredential(provider='anthropic', id=_e.get('id') or '', label=_e.get('label') or '',
                                         auth_type='oauth', priority=int(_e.get('priority') or 0),
                                         source=_e.get('source') or '', access_token='')
                    for _e in (fx.get('entries') or [])]
        _changed = mod._normalize_pool_priorities(fx.get('provider') or '', _entries)
        return f"{_changed}|{_j.dumps([_e.priority for _e in _entries])}|{_j.dumps([_e.id for _e in _entries])}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
