"""twin for hermes_cli/main.py:_termux_bundled_skills_fingerprint."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main.py"
    PY_FN = "_termux_bundled_skills_fingerprint"
    C_FN = "_termux_bundled_skills_fingerprint"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile, re as _re
        td = Path(tempfile.mkdtemp())
        skills = td / "skills"
        if fx.get("skills_exists"):
            skills.mkdir(parents=True, exist_ok=True)
            (skills / "f.txt").write_text(fx.get("skills_content") or "")
        ver_stub = types.ModuleType("hermes_cli.version_info")
        ver_stub.get_version_info = lambda: types.SimpleNamespace(commit=fx.get("commit"), derived_version=fx.get("derived_version"))
        saved_v = sys.modules.get("hermes_cli.version_info")
        saved_root = getattr(mod, "PROJECT_ROOT", None)
        saved_git = mod._read_git_revision_fingerprint
        try:
            sys.modules["hermes_cli.version_info"] = ver_stub
            if saved_root is not None:
                mod.PROJECT_ROOT = td
            mod._read_git_revision_fingerprint = lambda root: fx.get("git_fp")
            r = self._fn()
            return _re.sub(r":\d+:", ":MT:", r)
        finally:
            if saved_v is None:
                sys.modules.pop("hermes_cli.version_info", None)
            else:
                sys.modules["hermes_cli.version_info"] = saved_v
            if saved_root is not None:
                mod.PROJECT_ROOT = saved_root
            mod._read_git_revision_fingerprint = saved_git

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
