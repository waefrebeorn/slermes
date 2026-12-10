'''twin for batch227:get_env_prefer_dotenv.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/credential_pool.py'
    PY_FN = 'get_env_prefer_dotenv'
    C_FN = 'cc227_get_env_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = getattr(mod, 'load_env', None)
        _o2 = getattr(mod, '_get_secret', None)
        if _o1 is not None:
            mod.load_env = lambda: _copy.deepcopy(fx.get('env_file') or {})
        if _o2 is not None:
            mod._get_secret = lambda key, default='': fx.get('scoped') if fx.get('scoped') is not None else default
        try:
            return mod.get_env_prefer_dotenv(fx.get('key') or '')
        finally:
            if _o1 is not None:
                mod.load_env = _o1
            if _o2 is not None:
                mod._get_secret = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
