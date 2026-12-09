"""twin for agent/curator.py:save_state (temp home)."""
from pathlib import Path as _P

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/curator.py"
    PY_FN = "save_state"
    C_FN = "cur_save_state"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import tempfile as _tf
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.curator")
        home = _P(_tf.mkdtemp(prefix="wc_curstate_"))
        old_home = getattr(mod, "get_hermes_home", None)
        if old_home is not None:
            mod.get_hermes_home = lambda: home
        try:
            mod.save_state(fx.get("data"))
        finally:
            if old_home is not None:
                mod.get_hermes_home = old_home
        p = home / "skills" / ".curator_state"
        text = p.read_text(encoding="utf-8") if p.exists() else ""
        return text.replace(chr(10), chr(92) + "n")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
