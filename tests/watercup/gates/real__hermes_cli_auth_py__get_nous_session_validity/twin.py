'''twin for batch62:get_nous_session_validity.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth.py'
    PY_FN = 'get_nous_session_validity'
    C_FN = 'auth62_session_validity_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli.auth as _authmod
        import hermes_cli.auth_nous as _nm
        import copy as _copy
        def _load(pid):
            if fx.get('load_raises'):
                raise RuntimeError('loadfail')
            return _copy.deepcopy(fx.get('state'))
        _ogps, _ojwt = _authmod.get_provider_auth_state, _nm._state_invoke_jwt_status
        _authmod.get_provider_auth_state = _load
        _nm._state_invoke_jwt_status = lambda st, tok: fx.get('jwt_reason')
        try:
            return _nm.get_nous_session_validity()
        finally:
            _authmod.get_provider_auth_state = _ogps
            _nm._state_invoke_jwt_status = _ojwt

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
