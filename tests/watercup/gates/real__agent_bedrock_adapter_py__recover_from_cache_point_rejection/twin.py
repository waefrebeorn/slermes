'''twin for batch201:recover_from_cache_point_rejection.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/bedrock_adapter.py'
    PY_FN = 'recover_from_cache_point_rejection'
    C_FN = 'cc201_recover_cache_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = mod._CACHE_POINT_REJECTIONS
        mod._CACHE_POINT_REJECTIONS = {k: set(v) for k, v in (fx.get('rejections') or {}).items()}
        try:
            _r = mod.recover_from_cache_point_rejection(Exception(fx.get('exc_str') or ''),
                                                         _copy.deepcopy(fx.get('kwargs') or {}))
            _state = {k: sorted(v) for k, v in mod._CACHE_POINT_REJECTIONS.items()}
            return f"{_j.dumps(_r, sort_keys=True)}|{_j.dumps(_state, sort_keys=True)}"
        finally:
            mod._CACHE_POINT_REJECTIONS = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
