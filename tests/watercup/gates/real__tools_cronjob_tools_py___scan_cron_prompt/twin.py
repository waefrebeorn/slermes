"""twin for cron/prompt_scan.py:_scan_cron_prompt -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/prompt_scan.py"
    PY_FN = "_scan_cron_prompt"
    C_FN = "cron_prompt_sanitize_scan_prompt"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
