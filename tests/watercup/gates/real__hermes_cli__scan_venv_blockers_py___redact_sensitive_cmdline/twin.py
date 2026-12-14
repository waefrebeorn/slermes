"""twin for hermes_cli/_scan_venv_blockers.py:_redact_sensitive_cmdline -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/_scan_venv_blockers.py"
    PY_FN = "_redact_sensitive_cmdline"
    C_FN = "scanvb_redact_sensitive_cmdline"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
