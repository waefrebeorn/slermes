"""twin for tools/mcp_tool.py:_cache_mcp_audio_block (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/content.py"
    PY_FN = "_cache_mcp_audio_block"
    C_FN = "mcp_cache_audio_block"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
