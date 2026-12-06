"""twin for cli.py:_is_session_yolo_active (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_session_mixin.py"
    PY_FN = "_is_session_yolo_active"
    C_FN = "hcli_is_session_yolo_active"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
