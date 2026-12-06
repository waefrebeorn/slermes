"""twin for hermes_cli/security_audit.py:_http_post_json (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/a2a/tools.py"
    PY_FN = "_http_post_json"
    C_FN = "hermes_cli_security_audit_u_http_post_json"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
