"""twin for hermes_cli/config.py:get_env_value.

Fixtures "KEY|ENV|FILE" (ENV "-"=unset, \\n in FILE = newline).
Writes the .env fixture in a sandbox, patches get_env_path, sets env.
"""
import os
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "get_env_value"
    C_FN = "cfg_get_env_value"
    _SANDBOX = Path(__file__).resolve().parents[2] / "build" / "_cwd" / (Path(__file__).resolve().parent.name + "_twin")

    def call(self, inp, inputs, idx=0):
        key, rest = inp.split("|", 1)
        env_s, file_s = rest.split("|", 1)
        self._SANDBOX.mkdir(parents=True, exist_ok=True)
        env_path = self._SANDBOX / ".env"
        env_path.write_text(file_s.replace("\\n", "\n"), encoding="utf-8")
        had = key in os.environ
        old = os.environ.get(key)
        if env_s == "-":
            os.environ.pop(key, None)
        else:
            os.environ[key] = env_s
        saved_path = self._mod.get_env_path
        saved_load = self._mod.load_env
        self._mod.get_env_path = lambda: env_path
        self._mod.load_env = lambda: __import__("agent.secret_scope", fromlist=["load_env_file"]).load_env_file(env_path) if False else self._load_fixture(env_path)
        try:
            result = self._fn(key)
        finally:
            self._mod.get_env_path = saved_path
            self._mod.load_env = saved_load
            if had:
                os.environ[key] = old
            else:
                os.environ.pop(key, None)
        return result if result is not None else "none"

    def _load_fixture(self, env_path):
        from agent.secret_scope import load_env_file
        load_env_file.__globals__["_ENV_FILE_CACHE"].clear()
        return load_env_file(env_path)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
