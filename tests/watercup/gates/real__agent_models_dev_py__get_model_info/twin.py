'''twin for batch206:get_model_info.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/models_dev.py'
    PY_FN = 'get_model_info'
    C_FN = 'cc206_model_info_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _saved = {}
        def _patch(name, val):
            _saved[name] = getattr(mod, name, None)
            setattr(mod, name, val)
        _patch('_models_dev_id', lambda pid, config=None: _copy.deepcopy(fx.get('mdev_id')))
        _patch('_registry_models', lambda mid, allow_network=False: _copy.deepcopy(fx.get('models')))
        _patch('_iter_model_entries', lambda models, model_id, suffix_fallback=False, provider=None: iter([tuple(_copy.deepcopy(fx.get('mid_entry')))]))
        _patch('_apply_overrides', lambda pid, mid, entry, config=None: _copy.deepcopy(fx.get('raw')))
        _patch('_parse_model_info', lambda mid, raw, mdev: _copy.deepcopy(fx.get('parsed')))
        try:
            _r = mod.get_model_info('openai', 'gpt-5')
            return 'None' if _r is None else _j.dumps(_r, sort_keys=True)
        finally:
            for _n, _v in _saved.items():
                setattr(mod, _n, _v)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
