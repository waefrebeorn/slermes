'''twin for batch229:entries.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/credential_pool.py'
    PY_FN = 'entries'
    C_FN = 'cc229_entries_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, threading as _th, json as _j
        _cls = None
        for _v in vars(mod).values():
            if isinstance(_v, type) and 'entries' in vars(_v):
                _cls = _v
                break
        _obj = _cls.__new__(_cls)
        _obj._lock = _th.Lock()
        _obj._entries = [_types.SimpleNamespace(id=(e or {}).get('id'), last_status=(e or {}).get('last_status'),
                                                source=(e or {}).get('source')) for e in (fx.get('entries') or [])]
        _v = _obj.entries
        _r = _v() if callable(_v) else _v
        return _j.dumps([[e.id, e.last_status, e.source] for e in _r], sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
