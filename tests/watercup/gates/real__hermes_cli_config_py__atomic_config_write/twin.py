"""twin for hermes_cli/config.py:atomic_config_write.

Sandbox cfg.yaml fixtures "EXISTING_JSON|DATA_JSON" ("-" = no file).
Pack "<token>|<final dump>" mirroring the harness.
"""
import json
import os
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "atomic_config_write"
    C_FN = "config_py_atomic_config_write"
    _SANDBOX = Path(__file__).resolve().parents[2] / "build" / "_cwd" / (Path(__file__).resolve().parent.name + "_twin")

    def call(self, inp, inputs, idx=0):
        exist_s, data_s = inp.split("|", 1)
        self._SANDBOX.mkdir(parents=True, exist_ok=True)
        prev = os.getcwd()
        os.chdir(self._SANDBOX)
        try:
            return self._inner(exist_s, data_s)
        finally:
            os.chdir(prev)

    def _inner(self, exist_s, data_s):
        target = Path("cfg.yaml")
        try:
            target.unlink()
        except OSError:
            pass
        if exist_s != "-":
            target.write_text(exist_s, encoding="utf-8")
        from hermes_cli.config_backend import ConfigWriteError
        try:
            self._fn(target, json.loads(data_s))
        except (ConfigWriteError, RuntimeError) as e:
            if "omitted" in str(e):
                return "refuse-omitted|"
            return "refuse-other|"
        final = self._mod.read_user_config_raw(target)
        return "ok|" + json.dumps(final)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
