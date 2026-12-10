'''twin for batch178:_provider_request.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_llm.py'
    PY_FN = '_provider_request'
    C_FN = 'cc178_provider_request_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        import json as _j
        _o1 = mod._provider_request_body
        _o2 = mod._api_mode
        _o3 = mod._RELAY_PROTOCOL_BY_API_MODE
        mod._provider_request_body = lambda content, metadata: _copy.deepcopy(fx.get('intercepted_result') or {})
        mod._api_mode = lambda metadata: fx.get('api_mode')
        mod._RELAY_PROTOCOL_BY_API_MODE = _copy.deepcopy(fx.get('protocol_map') or {})
        _req = _types.SimpleNamespace(content=_copy.deepcopy(fx.get('content')), headers=_copy.deepcopy(fx.get('headers')))
        try:
            _r = mod._provider_request(_copy.deepcopy(fx.get('original') or {}), _req,
                                       relay_request_body=_copy.deepcopy(fx.get('relay_request_body') or {}),
                                       codec_baseline_body=_copy.deepcopy(fx.get('codec_baseline_body')),
                                       metadata={})
            return _j.dumps(_r, sort_keys=True)
        finally:
            mod._provider_request_body = _o1
            mod._api_mode = _o2
            mod._RELAY_PROTOCOL_BY_API_MODE = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
