'''twin for batch177:_relay_request_body.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_llm.py'
    PY_FN = '_relay_request_body'
    C_FN = 'cc177_relay_request_body_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _o1 = mod._api_mode
        _o2 = mod._CODEC_TOOL_NORMALIZERS
        mod._api_mode = lambda metadata: fx.get('api_mode')
        def _norm(body):
            body['normalized'] = True
        mod._CODEC_TOOL_NORMALIZERS = {fx.get('api_mode'): _norm} if fx.get('normalizer') else {}
        try:
            _r = mod._relay_request_body(_copy.deepcopy(fx.get('request') or {}), {})
            return _j.dumps(_r, sort_keys=True)
        finally:
            mod._api_mode = _o1
            mod._CODEC_TOOL_NORMALIZERS = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
