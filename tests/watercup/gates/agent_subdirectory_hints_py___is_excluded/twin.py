"""twin for agent/subdirectory_hints.py:_is_excluded."""
from pathlib import Path as _P

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/subdirectory_hints.py"
    PY_FN = "_is_excluded"
    C_FN = "shi_is_excluded_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import tempfile as _tf
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.subdirectory_hints")
        root = _P(_tf.mkdtemp(prefix="wc_subdir_")) / "work"
        root.mkdir(parents=True, exist_ok=True)
        obj = mod.DirectoryHintTracker.__new__(mod.DirectoryHintTracker) if hasattr(mod, "DirectoryHintTracker") else None
        if obj is None:
            for name in dir(mod):
                o = getattr(mod, name)
                if isinstance(o, type) and hasattr(o, "_is_excluded"):
                    obj = o.__new__(o)
                    break
        obj.working_dir = root
        return "true" if obj._is_excluded(root / (fx.get("path") or "")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
