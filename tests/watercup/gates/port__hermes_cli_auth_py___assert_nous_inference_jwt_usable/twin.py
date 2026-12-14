'''twin for batch68:_assert_nous_inference_jwt_usable.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth_nous.py'
    PY_FN = '_assert_nous_inference_jwt_usable'
    C_FN = 'auth68_assert_usable_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli.auth_nous as _nm
        import copy as _copy
        _o = _nm._state_invoke_jwt_status
        _nm._state_invoke_jwt_status = lambda st, tok: fx.get('reason')
        try:
            _nm._assert_nous_inference_jwt_usable(_copy.deepcopy(fx.get('state') or {}), access_token=fx.get('access_token'))
            return "ok"
        finally:
            _nm._state_invoke_jwt_status = _o

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
