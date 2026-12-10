'''twin for batch367:_multimodal_validation_error.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_multimodal_validation_error'
    C_FN = 'cc367_multimodal_err_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _captured = {}
        _o1 = getattr(mod, '_error_response', None)
        if _o1 is not None:
            def _fake(message, status, code=None, param=None):
                _captured['call'] = [message, status, code, param]
                return fx.get('response')
            mod._error_response = _fake
        try:
            _r = mod._multimodal_validation_error(ValueError(fx.get('exc_str') or ''), param=fx.get('param') or '')
            return f"{_j.dumps(_captured.get('call'), sort_keys=True)}|{_j.dumps(_r, sort_keys=True)}"
        finally:
            if _o1 is not None:
                mod._error_response = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
