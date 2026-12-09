"""twin for agent/shell_hooks.py:script_is_executable."""
from pathlib import Path as _P

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/shell_hooks.py"
    PY_FN = "script_is_executable"
    C_FN = "shk_script_is_executable"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import tempfile as _tf
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.shell_hooks")
        root = _P(_tf.mkdtemp(prefix="wc_shk_"))
        hook = root / "hook.py"
        if fx.get("file"):
            hook.write_text("x")
        kind = fx.get("command_kind") or ""
        if kind == "bare":
            cmd = str(hook)
        elif kind == "interp":
            cmd = "python3 %s" % hook
        elif kind == "quoted":
            cmd = '"%s"' % hook
        else:
            cmd = str(hook)
        return "true" if mod.script_is_executable(cmd) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
