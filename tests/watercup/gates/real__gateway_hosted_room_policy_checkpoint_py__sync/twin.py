"""twin for gateway/hosted_room_policy_checkpoint.py:sync (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_pause_record.py"
    PY_FN = "sync"
    C_FN = "sync"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
