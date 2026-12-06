"""twin for hermes_cli/config.py:get_project_root.

Builds the same dir trees under the twin cwd, points
_startup_fast.__file__ at the fixture package dir, and packs the
result with the cwd prefix rewritten to "<ROOT>".
"""
import os
from pathlib import Path

from watercup_twin_runtime import TwinBase


def _mk(rel):
    Path(rel).mkdir(parents=True, exist_ok=True)


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "get_project_root"
    C_FN = "config_get_project_root"

    def call(self, inp, inputs, idx=0):
        mode = inp.strip()
        anchor = "pkg"
        if mode == "flat":
            _mk("hermes_agent/compat")
            _mk("pkg")
        elif mode == "nested":
            _mk("hermes_agent/compat")
            _mk("mid/pkg")
            anchor = "mid/pkg"
        elif mode == "none":
            _mk("pkg")
        elif mode == "deep3":
            _mk("hermes_agent/compat")
            _mk("a/b/pkg")
            anchor = "a/b/pkg"
        import hermes_cli._startup_fast as sf
        saved = sf.__file__
        sf.__file__ = str(Path(anchor, "_startup_fast.py"))
        try:
            result = str(self._fn())
        finally:
            sf.__file__ = saved
        result = result.replace("\\", "/")
        cwd = os.getcwd().replace("\\", "/")
        if result.startswith(cwd):
            result = "<ROOT>" + result[len(cwd):]
        return result

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
