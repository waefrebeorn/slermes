"""twin for gateway/slash_commands.py:_handle_compress_command (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/slash_commands_session.py"
    PY_FN = "_handle_compress_command"
    C_FN = "_handle_compress_command"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
