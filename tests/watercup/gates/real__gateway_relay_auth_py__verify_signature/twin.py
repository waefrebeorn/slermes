"""twin for gateway/relay/auth.py:verify_signature (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "sitecopy/google/auth/crypt/__init__.py"
    PY_FN = "verify_signature"
    C_FN = "rlauth_verify_signature"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
