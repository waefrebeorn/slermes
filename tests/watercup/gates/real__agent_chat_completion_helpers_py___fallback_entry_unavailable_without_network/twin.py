'''twin for batch132:_fallback_entry_unavailable_without_network.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/chat_completion_helpers.py'
    PY_FN = '_fallback_entry_unavailable_without_network'
    C_FN = 'cc132_fallback_unavailable_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import hermes_cli.auth as _auth
        _o1 = _auth.get_provider_auth_state
        def _fake(provider):
            if fx.get('auth_raises'):
                raise RuntimeError('boom')
            _s = _copy.deepcopy(fx.get('auth_state'))
            return _s
        _auth.get_provider_auth_state = _fake
        try:
            _r = mod._fallback_entry_unavailable_without_network(None, _copy.deepcopy(fx.get('fb') or {}))
            return _r if isinstance(_r, str) else str(_r)
        finally:
            _auth.get_provider_auth_state = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
