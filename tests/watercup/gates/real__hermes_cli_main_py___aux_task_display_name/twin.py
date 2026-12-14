"""twin for hermes_cli/main_provider_setup.py:_aux_task_display_name -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main_provider_setup.py"
    PY_FN = "_aux_task_display_name"
    C_FN = "mn_aux_task_display_name"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
