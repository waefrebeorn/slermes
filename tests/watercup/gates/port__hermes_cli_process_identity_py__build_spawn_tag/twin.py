'''twin for hermes_cli/process_identity.py:build_spawn_tag.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/process_identity.py"
    PY_FN = "build_spawn_tag"
    C_FN = "pid35_build_spawn_tag_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import os as _os
        mod = _sys.modules.get("hermes_cli.process_identity")
        _o1 = getattr(mod, "_process_create_time", None)
        _o2 = getattr(mod, "install_id", None)
        _orig_pid = getattr(_os, "getpid", None)
        if _o1 is not None: mod._process_create_time = lambda: fx.get("create")
        if _o2 is not None: mod.install_id = lambda root = None: fx.get("install_id") or ""
        if _orig_pid is not None: _os.getpid = lambda: fx.get("pid") or 0
        try:
            return mod.build_spawn_tag(fx.get("purpose") or "")
        finally:
            if _o1 is not None: mod._process_create_time = _o1
            if _o2 is not None: mod.install_id = _o2
            if _orig_pid is not None: _os.getpid = _orig_pid

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
