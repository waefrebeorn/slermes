"""twin for hermes_cli/backup.py:_get_config_path_value (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/backup_restore.py"
    PY_FN = "_get_config_path_value"
    C_FN = "_get_config_path_value"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
