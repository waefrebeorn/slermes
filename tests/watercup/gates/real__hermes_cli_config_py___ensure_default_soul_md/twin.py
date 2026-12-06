"""twin for hermes_cli/config.py:_ensure_default_soul_md. Sandbox fixtures."""
import os
import shutil
from pathlib import Path

from watercup_twin_runtime import TwinBase

_BARE = (
    "# Hermes Agent Persona\n\n<!--\n"
    "This file defines the agent's personality and tone.\n"
    "The agent will embody whatever you write here.\n"
    "Edit this to customize how Hermes communicates with you.\n\n"
    "This file is loaded fresh each message -- no restart needed.\n"
    "Delete the contents (or this file) to use the default personality.\n-->"
)
_OLDGEN = (
    "You are Hermes Agent, an intelligent AI assistant created by Nous Research. You are helpful, "
    "knowledgeable, and direct. You assist users with a wide range of tasks including answering questions, "
    "writing and editing code, analyzing information, creative work, and executing actions via your tools. "
    "You communicate clearly, admit uncertainty when appropriate, and prioritize being genuinely useful over "
    "being verbose unless otherwise directed below. Be targeted and efficient in your exploration and "
    "investigations."
)


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_ensure_default_soul_md"
    C_FN = "config_py_ensure_default_soul_md"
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
        soul = Path("SOUL.md")
        if soul.is_dir() and not soul.is_symlink():
            shutil.rmtree(soul)
        elif soul.exists() or soul.is_symlink():
            soul.unlink()
        try:
            Path("target.md").unlink()
        except OSError:
            pass
        if mode == "legacy-bare":
            soul.write_text(_BARE, encoding="utf-8")
        elif mode == "legacy-oldgen":
            soul.write_text(_OLDGEN, encoding="utf-8")
        elif mode == "custom":
            soul.write_text("My custom persona.\n", encoding="utf-8")
        elif mode == "dangling":
            soul.symlink_to("no_such_target.md")
        elif mode == "worklink":
            Path("target.md").write_text(_BARE, encoding="utf-8")
            soul.symlink_to("target.md")
        elif mode == "dir":
            soul.mkdir()
        self._fn(Path("."))
        if soul.is_symlink():
            flag = "1"
        else:
            flag = "0"
        if soul.is_dir() and not soul.is_symlink():
            return flag + "|<dir>"
        if not soul.exists():
            return flag + "|<missing>"
        return flag + "|" + soul.read_text(encoding="utf-8")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
