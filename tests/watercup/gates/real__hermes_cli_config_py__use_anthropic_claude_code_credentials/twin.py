"""twin for hermes_cli/config.py:use_anthropic_claude_code_credentials. Sandbox .env fixtures."""
import os
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "use_anthropic_claude_code_credentials"
    C_FN = "cfg_use_anthropic_claude_code_credentials"
    _SANDBOX = Path(__file__).resolve().parents[2] / "build" / "_cwd" / (Path(__file__).resolve().parent.name + "_twin")

    def call(self, inp, inputs, idx=0):
        val, _, content = inp.partition("|")
        self._SANDBOX.mkdir(parents=True, exist_ok=True)
        prev = os.getcwd()
        os.chdir(self._SANDBOX)
        try:
            env_path = Path(".env")
            try:
                env_path.unlink()
            except OSError:
                pass
            if "|" in inp:
                env_path.write_text(content.replace("\\n", "\n"), encoding="utf-8")
            saved = self._mod.get_env_path
            self._mod.get_env_path = lambda: env_path
            os.environ["HERMES_HOME"] = "."
            try:
                self._fn()
            finally:
                self._mod.get_env_path = saved
            from agent.secret_scope import load_env_file
            load_env_file.__globals__["_ENV_FILE_CACHE"].clear()
            import json
            return json.dumps(load_env_file(env_path))
        finally:
            os.chdir(prev)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
