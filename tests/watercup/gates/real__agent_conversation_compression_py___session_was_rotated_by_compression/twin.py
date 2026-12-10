'''twin for batch151:_session_was_rotated_by_compression.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression_store.py'
    PY_FN = '_session_was_rotated_by_compression'
    C_FN = 'cc151_session_rotated_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        if fx.get('store_present'):
            _rec = fx.get('record')
            _store = _types.SimpleNamespace(sessions={} if not _rec else {'s1': _types.SimpleNamespace(
                ended_at=_rec.get('ended_at'), end_reason=_rec.get('end_reason'))})
            return str(mod._session_was_rotated_by_compression(object(), 's1', _store))
        _kind = fx.get('db_kind')
        if _kind == 'nogetter':
            _db = object()
        else:
            class _DB:
                def get_session(self, sid):
                    return _copy.deepcopy(fx.get('session'))
            _db = _DB()
        return str(mod._session_was_rotated_by_compression(_db, 's1'))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
