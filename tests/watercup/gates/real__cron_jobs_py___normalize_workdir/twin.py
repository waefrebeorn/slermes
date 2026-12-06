"""twin for cron/jobs.py:_normalize_workdir. Sandbox fixtures mirror harness."""
import os
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_normalize_workdir"
    C_FN = "cronjobs_normalize_workdir"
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
        cwd = os.getcwd()
        os.environ["USERPROFILE"] = cwd
        os.environ["HOME"] = cwd
        if mode == "existing":
            Path("realdir").mkdir(exist_ok=True)
            arg = str(Path(cwd) / "realdir")
        elif mode == "rel":
            arg = "relative/path"
        elif mode == "missing":
            arg = str(Path(cwd) / "no_such_dir_xyz")
        elif mode == "file":
            Path("afile.txt").write_text("x", encoding="utf-8")
            arg = str(Path(cwd) / "afile.txt")
        elif mode == "tilde":
            Path("realdir").mkdir(exist_ok=True)
            arg = "~/realdir"
        elif mode == "empty":
            arg = ""
        else:
            arg = mode
        try:
            result = self._fn(arg)
        except ValueError as e:
            msg = str(e)
            kind = "abs" if "absolute" in msg else ("missing" if "does not exist" in msg else "notdir")
            return "raise:" + kind
        if result is None:
            return "none"
        result = result.replace("\\", "/")
        cwdn = cwd.replace("\\", "/")
        if result.startswith(cwdn):
            result = "<CWD>" + result[len(cwdn):]
        return result

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
