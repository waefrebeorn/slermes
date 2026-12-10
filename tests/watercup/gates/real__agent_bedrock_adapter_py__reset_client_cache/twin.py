'''twin for batch202:reset_client_cache.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/bedrock_adapter.py'
    PY_FN = 'reset_client_cache'
    C_FN = 'cc202_reset_client_cache_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _names = ['_bedrock_runtime_client_cache', '_bedrock_control_client_cache', '_bedrock_openai_session_cache', '_bedrock_clients_by_home', '_inference_profile_model_cache', '_DEFAULT_WINDOW_WARNED']
        _saved = {}
        _vals = fx.get('caches') or {}
        for _i, _n in enumerate(_names):
            _saved[_n] = getattr(mod, _n)
            _v = _vals.get(str(_i), _vals.get(_n))
            setattr(mod, _n, _copy.deepcopy(_v) if _v is not None else {})
        try:
            mod.reset_client_cache()
            return '|'.join(_j.dumps(getattr(mod, _n), sort_keys=True) for _n in _names)
        finally:
            for _n, _v in _saved.items():
                setattr(mod, _n, _v)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
