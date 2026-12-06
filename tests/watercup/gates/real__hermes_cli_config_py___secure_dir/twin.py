"""twin for hermes_cli/config.py:_secure_dir (delegates to
hermes_constants.apply_secure_dir_policy).

Readonly-bit fixtures mirror the harness; twin chdirs into a private
sandbox (driver cwd is the repo root). Pack: "w"/"r"/"missing".
"""
import os
import stat as stat_mod
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_secure_dir"
    C_FN = "config_py_secure_dir"
    _SANDBOX = Path(__file__).resolve().parents[2] / "build" / "_cwd" / (Path(__file__).resolve().parent.name + "_twin")

    def call(self, inp, inputs, idx=0):
        mode = inp.strip()
        self._SANDBOX.mkdir(parents=True, exist_ok=True)
        prev = os.getcwd()
        os.chdir(self._SANDBOX)
        try:
            return self._inner(mode)
        finally:
            os.chdir(prev)

    def _inner(self, mode):
        target = Path("target")
        if target.exists():
            try:
                os.chmod(target, 0o777)
            except OSError:
                pass
            try:
                target.rmdir()
            except OSError:
                pass
        if mode != "missing":
            target.mkdir()
            os.chmod(target, 0o444)
        for k in ("HERMES_HOME_MODE", "HERMES_SKIP_CHMOD", "HERMES_CONTAINER", "HERMES_MANAGED"):
            os.environ.pop(k, None)
        os.environ["HERMES_HOME"] = "."
        if mode == "mode400":
            os.environ["HERMES_HOME_MODE"] = "400"
        elif mode == "mode777":
            os.environ["HERMES_HOME_MODE"] = "777"
        elif mode == "badmode":
            os.environ["HERMES_HOME_MODE"] = "8"
        elif mode == "skip":
            os.environ["HERMES_SKIP_CHMOD"] = "1"
        elif mode == "managed":
            os.environ["HERMES_MANAGED"] = "nixos"
        self._fn("target")
        if not target.exists():
            return "missing"
        return "w" if (target.stat().st_mode & stat_mod.S_IWRITE) else "r"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
