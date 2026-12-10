'''twin for batch93:model_supports_fast_mode.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/models.py'
    PY_FN = 'model_supports_fast_mode'
    C_FN = 'md93_model_supports_fast_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import agent.model_metadata as _mm
        _saves = []
        def _patch(obj, name, val):
            _saves.append((obj, name, getattr(obj, name)))
            setattr(obj, name, val)
        _patch(mod, 'BEDROCK_ULTRAFAST_ROUTES', set(fx.get('bedrock_routes') or []))
        _patch(mod, 'bedrock_fast_mode_overrides', lambda *a, **k: (object() if fx.get('bedrock_override') else None))
        _patch(mod, 'normalize_provider', lambda p=None: fx.get('normalized_provider'))
        _patch(_mm, 'is_grok_46_family', lambda m: bool(fx.get('grok')))
        try:
            return str(mod.model_supports_fast_mode(fx.get('model_id'), provider=fx.get('provider'), base_url=fx.get('base_url')))
        finally:
            for _o, _n, _v in reversed(_saves):
                setattr(_o, _n, _v)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
