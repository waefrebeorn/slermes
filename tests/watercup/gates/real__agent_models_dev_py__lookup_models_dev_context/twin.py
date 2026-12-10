'''twin for batch206:lookup_models_dev_context.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/models_dev.py'
    PY_FN = 'lookup_models_dev_context'
    C_FN = 'cc206_lookup_context_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _saved = {}
        def _patch(name, val):
            _saved[name] = getattr(mod, name, None)
            setattr(mod, name, val)
        _patch('_override_context_window', lambda p, m: _copy.deepcopy(fx.get('override_ctx')))
        _patch('_provider_model_capabilities', lambda p, m: {})
        _patch('_override_int', lambda caps, key: _copy.deepcopy(fx.get('declared_ctx')))
        _patch('_get_provider_models', lambda p, allow_network=False: _copy.deepcopy(fx.get('models')))
        _patch('_iter_model_entries', lambda models, model, suffix_fallback=True, provider=None: iter(
            [(mid, {'limit': {'context': ctx}} if ctx is not None else {}) for mid, ctx in (fx.get('entries') or [])]))
        _patch('_default_override_context', lambda p: _copy.deepcopy(fx.get('default_ctx')))
        try:
            _r = mod.lookup_models_dev_context('openai', 'gpt-5')
            return 'None' if _r is None else str(_r)
        finally:
            for _n, _v in _saved.items():
                setattr(mod, _n, _v)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
