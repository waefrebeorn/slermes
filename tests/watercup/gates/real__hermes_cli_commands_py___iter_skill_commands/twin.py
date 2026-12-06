"""twin for hermes_cli/commands.py:_iter_skill_commands (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase
import json as _j



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/commands_completion.py"
    PY_FN = "_iter_skill_commands"
    C_FN = "cmd_iter_skill_commands"

    def norm(self, c, result):
        c.valstr(_j.dumps(result, sort_keys=True, separators=(",", ":")) if result is not None else "null")


_t = _Twin()
trace = _t.trace
run = _t.run
