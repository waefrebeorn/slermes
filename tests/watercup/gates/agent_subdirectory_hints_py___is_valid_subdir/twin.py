"""twin for agent/subdirectory_hints.py:_is_valid_subdir."""
from pathlib import Path as _P

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/subdirectory_hints.py"
    PY_FN = "_is_valid_subdir"
    C_FN = "shi_is_valid_subdir_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import tempfile as _tf
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.subdirectory_hints")
        root = _P(_tf.mkdtemp(prefix="wc_subdir_")) / "work"
        root.mkdir(parents=True, exist_ok=True)
        for d in fx.get("dirs") or []:
            (root / d).mkdir(parents=True, exist_ok=True)
        cls = None
        for name in dir(mod):
            o = getattr(mod, name)
            if isinstance(o, type) and hasattr(o, "_is_valid_subdir"):
                cls = o
                break
        obj = cls.__new__(cls)
        obj.working_dir = root
        obj._loaded_dirs = {root / d for d in fx.get("loaded") or []}
        return "true" if obj._is_valid_subdir(root / (fx.get("path") or "")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
