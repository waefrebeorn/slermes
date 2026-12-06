"""twin for gateway/slash_commands.py:_handle_codex_runtime_command (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/slash_commands_model.py"
    PY_FN = "_handle_codex_runtime_command"
    C_FN = "_handle_codex_runtime_command"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
