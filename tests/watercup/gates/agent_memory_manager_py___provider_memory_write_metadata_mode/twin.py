"""twin for agent/memory_manager.py:MemoryManager._provider_memory_write_metadata_mode
(sig string exec'd onto a fake provider)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/memory_manager.py"
    PY_FN = "MemoryManager._provider_memory_write_metadata_mode"
    C_FN = "mm_provider_metadata_mode_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import types as _types
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.memory_manager")
        if fx.get("uninspectable"):
            prov = _types.SimpleNamespace(on_memory_write=42)
        else:
            ns = {}
            exec("def _f%s:\n    pass\n" % fx.get("sig"), ns)
            prov = _types.SimpleNamespace(on_memory_write=ns["_f"])
        return mod.MemoryManager._provider_memory_write_metadata_mode(prov)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
