"""twin for hermes_cli/config.py:require_readable_config_before_write.

Sandbox file fixtures mirror the harness; pack rc token:
0 empty-ok (missing/null), 1 dict, -3 parse refuse, -4 non-dict refuse.
"""
import os
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "require_readable_config_before_write"
    C_FN = "config_py_require_readable_config_before_write"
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
        target = Path("cfg.yaml")
        try:
            target.unlink()
        except OSError:
            pass
        if mode != "missing":
            target.write_text(mode.replace("\\n", "\n"), encoding="utf-8")
        try:
            result = self._fn(target)
        except Exception as e:
            name = type(e).__name__
            # ConfigWriteError messages embed fix instructions; the kind
            # token is what the C rc mirrors (-3 parse / -4 non-dict).
            msg = str(e)
            if "cannot be accessed" in msg or "cannot be read" in msg:
                return "-1"
            if "formatting error" in msg:
                return "-3"
            if "settings names" in msg:
                return "-4"
            return "raise:" + name
        if result is None or result == {}:
            # missing / null doc -> LIVE returns {} (rc 0); a real empty
            # mapping {} from a valid doc also lands here on both sides.
            return "0" if mode in ("missing", "null", "") else "1"
        return "1"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
