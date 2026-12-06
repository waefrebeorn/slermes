"""twin for hermes_cli/config.py:recommended_update_command.

Mirrors the harness modes: root and home both "." (HERMES_HOME="."),
files written in the twin cwd, get_project_root patched to Path(".").
"""
import os
from pathlib import Path

from watercup_twin_runtime import TwinBase

_MODES_ENV = {
    "managed-nixos": "nixos",
    "managed-true": "true",
    "managed-brew": "brew",
}


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "recommended_update_command"
    C_FN = "config_recommended_update_command_at"

    _SANDBOX = Path(__file__).resolve().parents[2] / "build" / "_cwd" / (Path(__file__).resolve().parent.name + "_twin")

    def call(self, inp, inputs, idx=0):
        # The twin driver cwd is the repo root -- fixture files and the
        # "."-anchored roots must live in a private sandbox, never there
        # (a ".git" cleanup at the repo root is a loaded rmtree).
        self._SANDBOX.mkdir(parents=True, exist_ok=True)
        _prev_cwd = os.getcwd()
        os.chdir(self._SANDBOX)
        try:
            return self._call_inner(inp, inputs, idx)
        finally:
            os.chdir(_prev_cwd)

    def _call_inner(self, inp, inputs, idx=0):
        mode = inp.strip()
        for name in (".install_method", ".managed", ".git"):
            try:
                p = Path(name)
                if p.is_dir():
                    import shutil
                    shutil.rmtree(p)
                else:
                    p.unlink()
            except OSError:
                pass
        os.environ.pop("HERMES_MANAGED", None)
        os.environ["HERMES_HOME"] = "."
        if mode in _MODES_ENV:
            os.environ["HERMES_MANAGED"] = _MODES_ENV[mode]
        elif mode == "managed-marker":
            Path(".managed").write_text("home-manager", encoding="utf-8")
        elif mode == "stamp-docker":
            Path(".install_method").write_text("docker", encoding="utf-8")
        elif mode == "stamp-apt":
            Path(".install_method").write_text("apt\n", encoding="utf-8")
        elif mode == "stamp-bogus":
            Path(".install_method").write_text("bogus", encoding="utf-8")
        elif mode == "stamp-nix":
            Path(".install_method").write_text("nix", encoding="utf-8")
        elif mode == "home-docker":
            Path(".install_method").write_text("docker", encoding="utf-8")
        elif mode == "gitdir":
            Path(".git").write_text("gitdir: ../.git/worktrees/x", encoding="utf-8")
        saved_root = self._mod.get_project_root
        self._mod.get_project_root = lambda: Path(".")
        try:
            return self._fn()
        finally:
            self._mod.get_project_root = saved_root

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
