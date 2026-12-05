"""twin for hermes_cli/web_server.py:_start_parent_death_watchdog (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_lifecycle.py"
    PY_FN = "_start_parent_death_watchdog"
    C_FN = "_start_parent_death_watchdog"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
