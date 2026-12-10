'''twin for batch198:bedrock_openai_region_from_base_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/bedrock_adapter.py'
    PY_FN = 'bedrock_openai_region_from_base_url'
    C_FN = 'cc198_region_from_url_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _r = mod.bedrock_openai_region_from_base_url(fx.get('base_url'))
        return 'None' if _r is None else str(_r)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
