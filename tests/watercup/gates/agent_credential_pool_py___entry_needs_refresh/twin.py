"""twin for agent/credential_pool.py:CredentialPool._entry_needs_refresh
(provider + seam decisions injected per fixture)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/credential_pool.py"
    PY_FN = "CredentialPool._entry_needs_refresh"
    C_FN = "cp_entry_needs_refresh"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.credential_pool")
        entry = mod.PooledCredential.__new__(mod.PooledCredential)
        efx = fx.get("entry") or {}
        entry.auth_type = efx.get("auth_type")
        entry.access_token = efx.get("access_token")
        pool = mod.CredentialPool.__new__(mod.CredentialPool)
        pool.provider = fx.get("provider") or ""
        expiring = bool(fx.get("expiring"))
        saved = (mod.plugin_refresh_hook, mod.plugin_row_is_expiring,
                 mod._codex_access_token_is_expiring,
                 mod.auth_mod._xai_access_token_is_expiring,
                 mod.auth_mod._xai_proactive_refresh_skew_seconds)
        try:
            mod.plugin_refresh_hook = lambda p: (object() if fx.get("hook") else None)
            mod.plugin_row_is_expiring = lambda e, unreadable=False: expiring
            mod._codex_access_token_is_expiring = lambda tok, skew=None: expiring
            mod.auth_mod._xai_access_token_is_expiring = lambda tok, skew=None: expiring
            mod.auth_mod._xai_proactive_refresh_skew_seconds = lambda tok: 300
            return "true" if pool._entry_needs_refresh(entry) else "false"
        finally:
            (mod.plugin_refresh_hook, mod.plugin_row_is_expiring,
             mod._codex_access_token_is_expiring,
             mod.auth_mod._xai_access_token_is_expiring,
             mod.auth_mod._xai_proactive_refresh_skew_seconds) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
