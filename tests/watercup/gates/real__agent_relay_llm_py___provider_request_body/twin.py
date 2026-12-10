'''twin for batch176:_provider_request_body.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_llm.py'
    PY_FN = '_provider_request_body'
    C_FN = 'cc176_provider_body_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _o1 = mod._api_mode
        _o2 = mod._rewrite_tools
        mod._api_mode = lambda metadata: fx.get('api_mode')
        def _rewrite(body, pred, fn):
            if 'tools' in body:
                body['tools'] = [fn(t) if pred(t) else t for t in body['tools']]
        mod._rewrite_tools = _rewrite
        try:
            _r = mod._provider_request_body(_copy.deepcopy(fx.get('content') or {}), {})
            return _j.dumps(_r, sort_keys=True)
        finally:
            mod._api_mode = _o1
            mod._rewrite_tools = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
