'''twin for batch198:bedrock_openai_base_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/bedrock_adapter.py'
    PY_FN = 'bedrock_openai_base_url'
    C_FN = 'cc198_openai_base_url_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = mod.resolve_bedrock_runtime_region
        mod.resolve_bedrock_runtime_region = lambda: fx.get('resolved_region') or ''
        try:
            return mod.bedrock_openai_base_url(fx.get('region'))
        finally:
            mod.resolve_bedrock_runtime_region = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
