"""twin for hermes_cli/config.py:detect_install_method. Sandbox root/home."""
import os
import shutil
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "detect_install_method"
    C_FN = "config_detect_install_method"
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
        for name in ("rootdir", "homedir"):
            shutil.rmtree(name, ignore_errors=True)
        Path("rootdir/hermes_agent").mkdir(parents=True)
        Path("homedir").mkdir()
        os.environ.pop("HERMES_MANAGED", None)
        os.environ["HERMES_HOME"] = "homedir"
        if mode == "rootstamp":
            Path("rootdir/.install_method").write_text("docker", encoding="utf-8")
        elif mode == "rootstamp-bogus":
            Path("rootdir/.install_method").write_text("bogus", encoding="utf-8")
        elif mode == "homestamp-git":
            Path("homedir/.install_method").write_text("git", encoding="utf-8")
        elif mode == "homestamp-docker":
            Path("homedir/.install_method").write_text("docker", encoding="utf-8")
        elif mode == "managed-env":
            os.environ["HERMES_MANAGED"] = "NixOS"
        elif mode == "managed-marker":
            Path("homedir/.managed").write_text("home-manager", encoding="utf-8")
        elif mode == "gitdir":
            Path("rootdir/.git").mkdir()
        elif mode == "gitfile":
            Path("rootdir/.git").write_text("gitdir: ../.git/worktrees/x", encoding="utf-8")
        saved_root = self._mod.get_project_root
        self._mod.get_project_root = lambda: Path("rootdir")
        try:
            return self._fn()
        finally:
            self._mod.get_project_root = saved_root

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
