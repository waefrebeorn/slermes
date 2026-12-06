"""twin for hermes_cli/web_server.py:_gateway_intentionally_stopped (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_cron.py"
    PY_FN = "_gateway_intentionally_stopped"
    C_FN = "_gateway_intentionally_stopped"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
