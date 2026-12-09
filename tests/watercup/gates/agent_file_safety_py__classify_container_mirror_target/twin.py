"""twin for agent/file_safety.py:classify_container_mirror_target."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/file_safety.py"
    PY_FN = "classify_container_mirror_target"
    C_FN = "classify_container_mirror_target"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.file_safety")
        r = mod.classify_container_mirror_target(fx.get("path") or "", fx.get("mirror_prefix"))
        if r is None:
            return "null"
        return str(r["inner_path"]).replace("\\", "/")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
