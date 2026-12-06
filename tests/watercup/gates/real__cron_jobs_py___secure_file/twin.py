"""twin for cron/jobs.py:_secure_file (delegates to config secure helpers)."""
import os
import stat as stat_mod
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_secure_file"
    C_FN = "cronjobs_secure_file"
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
        if target.is_dir():
            try: os.chmod(target, 0o777)
            except OSError: pass
            target.rmdir()
        elif target.exists():
            target.unlink()
        if mode != "missing":
            target.mkdir()
            os.chmod(target, 0o444)
        for k in ("HERMES_MANAGED", "HERMES_SKIP_CHMOD", "HERMES_CONTAINER", "HERMES_HOME_MODE"):
            os.environ.pop(k, None)
        os.environ["HERMES_HOME"] = "."
        if mode == "managed":
            os.environ["HERMES_MANAGED"] = "nixos"
        elif mode == "skip":
            os.environ["HERMES_SKIP_CHMOD"] = "1"
        elif mode == "mode777":
            os.environ["HERMES_HOME_MODE"] = "777"
        self._fn(target)
        if not target.exists():
            return "missing"
        return "w" if (target.stat().st_mode & stat_mod.S_IWRITE) else "r"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
