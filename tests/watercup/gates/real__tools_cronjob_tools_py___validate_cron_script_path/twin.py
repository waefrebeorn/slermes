"""twin for tools/cronjob_tools.py:_validate_cron_script_path (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "cron/job_args.py"
    PY_FN = "_validate_cron_script_path"
    C_FN = "_validate_cron_script_path"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
