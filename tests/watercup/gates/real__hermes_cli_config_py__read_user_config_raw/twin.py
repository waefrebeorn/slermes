"""twin for hermes_cli/config.py:read_user_config_raw. Sandbox cfg.yaml."""
import json
import os
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "read_user_config_raw"
    C_FN = "read_user_config_raw"
    _SANDBOX = Path(__file__).resolve().parents[2] / "build" / "_cwd" / (Path(__file__).resolve().parent.name + "_twin")

    def call(self, inp, inputs, idx=0):
        self._SANDBOX.mkdir(parents=True, exist_ok=True)
        prev = os.getcwd()
        os.chdir(self._SANDBOX)
        try:
            target = Path("cfg.yaml")
            try:
                target.unlink()
            except OSError:
                pass
            if inp != "MISSING":
                target.write_text(inp.replace("\\n", "\n"), encoding="utf-8")
            return json.dumps(self._fn(target))
        finally:
            os.chdir(prev)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
