"""twin for agent/credential_pool.py:CredentialPool._sync_nous_entry_from_auth_store."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/credential_pool.py'
    PY_FN = 'CredentialPool._sync_nous_entry_from_auth_store'
    C_FN = 'cp56_sync_nous_entry_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import contextlib as _ctx
        e = fx.get('entry') or {}
        pool = mod.CredentialPool.__new__(mod.CredentialPool)
        pool.provider = fx.get('provider') or ''
        entry = mod.PooledCredential(
            provider=e.get('provider') or '', id=e.get('id') or '', label=e.get('label') or '',
            auth_type=e.get('auth_type') or '', priority=e.get('priority') or 0,
            source=e.get('source') or '', access_token=e.get('access_token') or '',
            refresh_token=e.get('refresh_token'), expires_at=e.get('expires_at'),
            agent_key=e.get('agent_key'), agent_key_expires_at=e.get('agent_key_expires_at'),
            inference_base_url=e.get('inference_base_url'), last_status=e.get('last_status'),
            last_status_at=e.get('last_status_at'), last_error_code=e.get('last_error_code'),
            last_error_reason=e.get('last_error_reason'), last_error_message=e.get('last_error_message'),
            last_error_reset_at=e.get('last_error_reset_at'),
            extra=_copy.deepcopy(e.get('extra') or {}))
        pool._replace_entry = lambda a, b: None
        pool._persist = lambda: None
        pool._find = lambda f: None
        _olk, _ols, _olp = mod._auth_store_lock, mod._load_auth_store, mod._load_provider_state
        def _load():
            if fx.get('load_raises'):
                raise RuntimeError('loadfail')
            return {}
        mod._auth_store_lock = lambda: _ctx.nullcontext()
        mod._load_auth_store = _load
        mod._load_provider_state = lambda store, pid: _copy.deepcopy(fx.get('state'))
        try:
            updated = pool._sync_nous_entry_from_auth_store(entry)
        finally:
            mod._auth_store_lock, mod._load_auth_store, mod._load_provider_state = _olk, _ols, _olp
        fields = ("access_token", "refresh_token", "expires_at", "agent_key",
                  "agent_key_expires_at", "inference_base_url", "last_status",
                  "last_status_at", "last_error_code", "last_error_reason",
                  "last_error_message", "last_error_reset_at")
        out = {k: getattr(updated, k) for k in fields}
        out["extra"] = updated.extra
        return out

    def norm(self, c, result):
        import json as _j
        c.valstr(_j.dumps(result, sort_keys=True))


_t = _Twin()
trace = _t.trace
run = _t.run
