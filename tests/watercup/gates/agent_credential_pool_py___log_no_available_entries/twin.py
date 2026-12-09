"""twin for agent/credential_pool.py:CredentialPool._log_no_available_entries."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/credential_pool.py"
    PY_FN = "CredentialPool._log_no_available_entries"
    C_FN = "cpl_log_no_available_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import types as _t
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.credential_pool")
        pool = mod.CredentialPool.__new__(mod.CredentialPool)
        pool.provider = "test"
        pool._last_no_entries_log_at = fx.get("last")
        old = mod.time
        mod.time = _t.SimpleNamespace(monotonic=lambda: fx.get("now") or 0.0)
        try:
            pool._log_no_available_entries()
        finally:
            mod.time = old
        if pool._last_no_entries_log_at == fx.get("last"):
            return "skipped"
        v = pool._last_no_entries_log_at
        return "logged:%s" % (int(v) if float(v).is_integer() else repr(float(v)))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
