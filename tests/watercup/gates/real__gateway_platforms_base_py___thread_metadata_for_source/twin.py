'''twin for batch241:_thread_metadata_for_source.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = '_thread_metadata_for_source'
    C_FN = 'cc241_thread_metadata_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j, types as _types
        _s = _copy.deepcopy(fx.get('source') or {})
        _pv = _s.get('platform_value')
        try:
            _plat = mod.Platform(_pv) if _pv else None
        except Exception:
            _plat = _pv
        _src = _types.SimpleNamespace(thread_id=_s.get('thread_id'), platform=_plat,
                                      scope_id=_s.get('scope_id'), chat_type=_s.get('chat_type'),
                                      message_id=_s.get('message_id'), profile=_s.get('profile'))
        _r = mod._thread_metadata_for_source(_src, fx.get('reply_to'))
        return _j.dumps(_r, sort_keys=True) if _r is not None else 'None'

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
