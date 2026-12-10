'''twin for batch198:_model_supports_prompt_cache.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/bedrock_adapter.py'
    PY_FN = '_model_supports_prompt_cache'
    C_FN = 'cc198_supports_prompt_cache_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = mod._CACHE_POINT_PATTERNS
        _o2 = mod._resolve_inference_profile_model_id
        mod._CACHE_POINT_PATTERNS = tuple(fx.get('patterns') or [])
        mod._resolve_inference_profile_model_id = lambda arn: fx.get('resolved_model') or ''
        try:
            return str(mod._model_supports_prompt_cache(fx.get('model_id')))
        finally:
            mod._CACHE_POINT_PATTERNS = _o1
            mod._resolve_inference_profile_model_id = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
