"""twin for tools/discord_tool.py:_add_role (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "sitecopy/discord/guild.py"
    PY_FN = "_add_role"
    C_FN = "_add_role"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
