'''twin for batch431:_fast_mode_route_supported.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/models.py'
    PY_FN = '_fast_mode_route_supported'
    C_FN = 'cc431_fast_route_supported_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_is_anthropic_fast_model', None)
        if _o1 is not None:
            mod._is_anthropic_fast_model = lambda mid: bool(fx.get('fast_model'))
        _mm = __import__('agent.model_metadata', fromlist=['is_grok_46_family'])
        _o2 = getattr(_mm, 'is_grok_46_family', None)
        _mm.is_grok_46_family = lambda s: bool(fx.get('grok'))
        _fr = __import__('hermes_cli.models_fast_regions', fromlist=['openai_fast_region_allows'])
        _o3 = getattr(_fr, 'openai_fast_region_allows', None)
        _fr.openai_fast_region_allows = lambda b, mid, tier=None: bool(fx.get('openai_allows'))
        _o4 = getattr(mod, 'normalize_provider', None)
        if _o4 is not None:
            mod.normalize_provider = lambda p: p if fx.get('provider_ok') else 'other-provider'
        _host = fx.get('host') or ''
        _url = f"https://{_host}/v1" if _host else ''
        try:
            return str(mod._fast_mode_route_supported('m', fx.get('provider'), _url))
        finally:
            if _o1 is not None:
                mod._is_anthropic_fast_model = _o1
            if _o2 is not None:
                _mm.is_grok_46_family = _o2
            if _o3 is not None:
                _fr.openai_fast_region_allows = _o3
            if _o4 is not None:
                mod.normalize_provider = _o4

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
