"""twin for hermes_cli/web_server.py:_create_cron_job_sync (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_cron.py"
    PY_FN = "_create_cron_job_sync"
    C_FN = "_create_cron_job_sync"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
