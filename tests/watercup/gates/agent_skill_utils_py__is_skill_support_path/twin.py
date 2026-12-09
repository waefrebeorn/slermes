"""twin for agent/skill_utils.py:is_skill_support_path (temp tree per fixture)."""
from pathlib import Path as _P

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/skill_utils.py"
    PY_FN = "is_skill_support_path"
    C_FN = "skill_is_support_path_root"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import tempfile as _tf
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.skill_utils")
        root = _P(_tf.mkdtemp(prefix="wc_skill_"))
        for rel in fx.get("skill_md") or []:
            f = root / rel
            f.parent.mkdir(parents=True, exist_ok=True)
            f.write_text("x")
        return "true" if mod.is_skill_support_path(fx.get("path") or "", root=root) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
