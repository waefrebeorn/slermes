"""twin for agent/credential_pool.py:CredentialPool.has_available
(time seam faked; resync identity for these rows; persist stubbed)."""
from watercup_twin_runtime import TwinBase


def _entry(mod, e):
    ent = mod.PooledCredential.__new__(mod.PooledCredential)
    ent.id = e.get("id") or "x"
    ent.provider = "openai"
    ent.auth_type = e.get("auth_type")
    ent.access_token = e.get("access_token")
    ent.source = e.get("source") or ""
    ent.last_status = e.get("last_status")
    ent.last_status_at = e.get("last_status_at")
    ent.last_error_code = e.get("last_error_code")
    ent.last_error_reset_at = e.get("last_error_reset_at")
    ent.failure_reason = e.get("failure_reason")
    ent.model_cooldowns = e.get("model_cooldowns")
    ent.label = e.get("label") or ""
    ent.last_error_reason = e.get("last_error_reason")
    # PooledCredential.__getattr__ falls back to self.extra for unset fields
    # (cooldown_kind, transient_strikes, ...); without it every probe raises
    ent.extra = dict(e.get("extra") or {})
    return ent


class _Twin(TwinBase):
    PY_MODULE = "agent/credential_pool.py"
    PY_FN = "CredentialPool.has_available"
    C_FN = "cpl_has_available_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import threading as _th
        import types as _types
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.credential_pool")
        pool = mod.CredentialPool.__new__(mod.CredentialPool)
        pool._lock = _th.RLock()
        pool._entries = [_entry(mod, e) for e in fx.get("entries") or []]
        pool.provider = "openai"
        pool._persist = lambda **kw: None
        old_time = mod.time
        mod.time = _types.SimpleNamespace(time=lambda: fx.get("now") or 0.0)
        sub = _sys.modules.get("agent.credential_pool_model_cooldowns")
        old_sub_time = sub.time if sub is not None else None
        if sub is not None:
            sub.time = mod.time
        try:
            return "true" if pool.has_available(model=fx.get("model")) else "false"
        finally:
            mod.time = old_time
            if sub is not None:
                sub.time = old_sub_time

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
