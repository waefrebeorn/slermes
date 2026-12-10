'''twin for batch203:_get_models_dev_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/models_dev.py'
    PY_FN = '_get_models_dev_url'
    C_FN = 'cc203_models_dev_url_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = mod._cfg_get
        _o2 = mod.MODELS_DEV_URL
        mod._cfg_get = lambda *keys, default=None, config=None: _copy.deepcopy(fx.get('cfg_url'))
        mod.MODELS_DEV_URL = fx.get('module_url') or ''
        try:
            return mod._get_models_dev_url()
        finally:
            mod._cfg_get = _o1
            mod.MODELS_DEV_URL = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
