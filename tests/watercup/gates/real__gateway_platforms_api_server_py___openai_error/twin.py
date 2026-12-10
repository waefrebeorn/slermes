'''twin for batch366:_openai_error.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_openai_error'
    C_FN = 'cc366_openai_error_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _o1 = getattr(mod, '_redact_api_error_text', None)
        if _o1 is not None:
            mod._redact_api_error_text = lambda text: fx.get('redacted')
        try:
            _r = mod._openai_error(fx.get('message') or '', fx.get('err_type') or 'invalid_request_error', fx.get('param'), fx.get('code'))
            return _j.dumps(_r, sort_keys=True)
        finally:
            if _o1 is not None:
                mod._redact_api_error_text = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
