"""twin for agent/memory_manager.py:MemoryManager._memory_tool_result_succeeded."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/memory_manager.py"
    PY_FN = "MemoryManager._memory_tool_result_succeeded"
    C_FN = "mm_memory_result_succeeded_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.memory_manager")
        return "true" if mod.MemoryManager._memory_tool_result_succeeded(bytes.fromhex(fx["result_hex"]).decode() if "result_hex" in fx else fx.get("result")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
