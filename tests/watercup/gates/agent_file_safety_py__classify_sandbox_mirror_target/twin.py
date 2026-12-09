"""twin for agent/file_safety.py:classify_sandbox_mirror_target
(render: inner_path or null; separators normalized)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/file_safety.py"
    PY_FN = "classify_sandbox_mirror_target"
    C_FN = "classify_sandbox_mirror_target"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.file_safety")
        r = mod.classify_sandbox_mirror_target(fx.get("path") or "")
        if r is None:
            return "null"
        return str(r["inner_path"]).replace("\\", "/")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
