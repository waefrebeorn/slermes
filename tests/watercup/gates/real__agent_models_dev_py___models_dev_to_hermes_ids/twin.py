'''twin for batch111:_models_dev_to_hermes_ids.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/models_dev.py'
    PY_FN = '_models_dev_to_hermes_ids'
    C_FN = 'cc111_to_hermes_ids_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _op = mod.PROVIDER_TO_MODELS_DEV
        _of = mod._profile_models_dev_ids
        mod.PROVIDER_TO_MODELS_DEV = dict(fx.get('provider_map') or {})
        mod._profile_models_dev_ids = lambda: dict(fx.get('profiles') or {})
        _os = mod._MODELS_DEV_TO_PROVIDER
        mod._MODELS_DEV_TO_PROVIDER = None
        try:
            return _j.dumps(mod._models_dev_to_hermes_ids(fx.get('mdev_id') or ''), sort_keys=True)
        finally:
            mod.PROVIDER_TO_MODELS_DEV = _op
            mod._profile_models_dev_ids = _of
            mod._MODELS_DEV_TO_PROVIDER = _os

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
