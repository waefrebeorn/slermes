"""twin for agent/credential_pool.py:_single_use_refresh_lock_timeout."""
import os as _os

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/credential_pool.py"
    PY_FN = "CredentialPool._single_use_refresh_lock_timeout"
    C_FN = "cpl_single_use_lock_timeout_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.credential_pool")
        pool = mod.CredentialPool.__new__(mod.CredentialPool)
        pool.provider = fx.get("provider") or ""
        env = fx.get("env") or {}
        saved = {k: _os.environ.get(k) for k in env}
        for k, v in env.items():
            if v is None:
                _os.environ.pop(k, None)
            else:
                _os.environ[k] = v
        try:
            return repr(float(pool._single_use_refresh_lock_timeout()))
        finally:
            for k, v in saved.items():
                if v is None:
                    _os.environ.pop(k, None)
                else:
                    _os.environ[k] = v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
