"""twin for hermes_cli/auth.py:get_nous_auth_status_local."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth_nous.py'
    PY_FN = 'get_nous_auth_status_local'
    C_FN = 'auth61_get_nous_auth_status_local_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys
        import copy as _copy
        import hermes_cli.auth_nous as _nm
        import hermes_cli.auth as _authmod
        import hermes_cli.anon_auth as _anon
        def _load(pid):
            if fx.get('load_raises'):
                raise RuntimeError('loadfail')
            return _copy.deepcopy(fx.get('state'))
        _ogps = _authmod.get_provider_auth_state
        _ogw = _anon.guest_without_free_tier
        _ojwt = _nm._state_invoke_jwt_status
        _olerr = _nm._terminal_quarantine_marker
        _osnap = _nm._snapshot_nous_pool_status
        _ogea = _nm.nous_grant_expires_at
        _ogex = _nm.nous_grant_expiring
        _authmod.get_provider_auth_state = _load
        _anon.guest_without_free_tier = lambda st: bool(fx.get('guest_without_free_tier'))
        _nm._state_invoke_jwt_status = lambda st, tok: fx.get('jwt_reason')
        _nm._terminal_quarantine_marker = lambda st: _copy.deepcopy(fx.get('last_err'))
        _nm._snapshot_nous_pool_status = lambda: _copy.deepcopy(fx.get('snapshot') or {})
        _nm.nous_grant_expires_at = lambda st: fx.get('grant_expires_at')
        _nm.nous_grant_expiring = lambda st: bool(fx.get('grant_expiring'))
        try:
            return _nm.get_nous_auth_status_local()
        finally:
            _authmod.get_provider_auth_state = _ogps
            _anon.guest_without_free_tier = _ogw
            _nm._state_invoke_jwt_status = _ojwt
            _nm._terminal_quarantine_marker = _olerr
            _nm._snapshot_nous_pool_status = _osnap
            _nm.nous_grant_expires_at = _ogea
            _nm.nous_grant_expiring = _ogex

    def norm(self, c, result):
        import json as _j
        c.valstr(_j.dumps(result, sort_keys=True))


_t = _Twin()
trace = _t.trace
run = _t.run
