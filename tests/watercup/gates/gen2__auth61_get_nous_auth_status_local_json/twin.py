"""generated twin (gen2 seam) for hermes_cli/auth_nous.py:get_nous_auth_status_local"""
import json as _j
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth_nous.py"
    PY_FN = "get_nous_auth_status_local"
    C_FN = "auth61_get_nous_auth_status_local_json"

    def call(self, inp, inputs, idx=0):
        import copy as _copy
        import hermes_cli.auth as _authmod
        import hermes_cli.auth_nous as _nm
        import hermes_cli.anon_auth as _anon

        fx = _j.loads(inp)
        if not isinstance(fx, dict):
            return "null"

        def _load(pid):
            if fx.get("load_raises"):
                raise RuntimeError("loadfail")
            return _copy.deepcopy(fx.get("state"))

        orig_gps = _authmod.get_provider_auth_state
        orig_gw = _anon.guest_without_free_tier
        orig_jwt = _nm._state_invoke_jwt_status
        orig_lm = _nm._terminal_quarantine_marker
        orig_snap = _nm._snapshot_nous_pool_status
        orig_gea = _nm.nous_grant_expires_at
        orig_gex = _nm.nous_grant_expiring

        _authmod.get_provider_auth_state = _load
        _anon.guest_without_free_tier = lambda st: bool(fx.get("guest_without_free_tier"))
        _nm._state_invoke_jwt_status = lambda st, tok: fx.get("jwt_reason")
        _nm._terminal_quarantine_marker = lambda st: _copy.deepcopy(fx.get("last_err"))
        _nm._snapshot_nous_pool_status = lambda: _copy.deepcopy(fx.get("snapshot") or {})
        _nm.nous_grant_expires_at = lambda st: fx.get("grant_expires_at")
        _nm.nous_grant_expiring = lambda st: bool(fx.get("grant_expiring"))
        try:
            return _nm.get_nous_auth_status_local()
        finally:
            _authmod.get_provider_auth_state = orig_gps
            _anon.guest_without_free_tier = orig_gw
            _nm._state_invoke_jwt_status = orig_jwt
            _nm._terminal_quarantine_marker = orig_lm
            _nm._snapshot_nous_pool_status = orig_snap
            _nm.nous_grant_expires_at = orig_gea
            _nm.nous_grant_expiring = orig_gex

    def norm(self, c, result):
        c.valstr(_j.dumps(result, sort_keys=True))


_t = _Twin()
trace = _t.trace
run = _t.run
