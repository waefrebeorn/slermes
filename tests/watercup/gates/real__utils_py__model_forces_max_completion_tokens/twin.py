"""twin for utils/files.py:model_forces_max_completion_tokens -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "utils/files.py"
    PY_FN = "model_forces_max_completion_tokens"
    C_FN = "util_model_forces_max_completion_tokens"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
