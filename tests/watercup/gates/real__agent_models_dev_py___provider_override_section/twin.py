'''twin for batch114:_provider_override_section.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/models_dev.py'
    PY_FN = '_provider_override_section'
    C_FN = 'cc114_provider_section_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _o1 = mod._load_model_overrides
        _o2 = mod.models_dev_id_for
        _o3 = mod._models_dev_to_hermes_ids
        mod._load_model_overrides = lambda config=None: _copy.deepcopy(fx.get('overrides') or {})
        mod.models_dev_id_for = lambda provider_key: fx.get('mdev_id')
        mod._models_dev_to_hermes_ids = lambda mdev_id: list(fx.get('hermes_ids') or [])
        try:
            _r = mod._provider_override_section(fx.get('provider') or '')
            return _j.dumps(_r, sort_keys=True) if _r is not None else 'None'
        finally:
            mod._load_model_overrides = _o1
            mod.models_dev_id_for = _o2
            mod._models_dev_to_hermes_ids = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
