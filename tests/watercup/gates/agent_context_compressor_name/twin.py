"""twin for agent/context_compressor.py:name (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "name"
    C_FN = "name"

    def call(self, inp, inputs, idx=0):
        import sys as _sys
        mod = _sys.modules.get("agent.context_compressor")
        obj = mod.ContextCompressor(model="m", config_context_length=100000,
                                    quiet_mode=True)
        return obj.name

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
