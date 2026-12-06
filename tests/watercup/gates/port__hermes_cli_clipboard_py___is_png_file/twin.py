"""twin for hermes_cli/clipboard.py:_is_png_file.

Fixture = hex-encoded file content ("missing" = absent file); the twin
materializes the same fixture.bin the harness writes, then calls LIVE.
"""
import os
from pathlib import Path

from watercup_twin_runtime import TwinBase

_GATE = Path(__file__).resolve().parent
_SANDBOX = _GATE.parents[1] / "build" / "_cwd" / "port__hermes_cli_clipboard_py___is_png_file_twin"
_FIXTURE = _SANDBOX / "fixture.bin"


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/clipboard.py"
    PY_FN = "_is_png_file"
    C_FN = "clipboard_is_png_file"

    def call(self, inp, inputs, idx=0):
        _SANDBOX.mkdir(parents=True, exist_ok=True)
        if inp.strip() == "missing":
            try:
                _FIXTURE.unlink()
            except OSError:
                pass
        else:
            _FIXTURE.write_bytes(bytes.fromhex(inp.strip()))
        return self._fn(_FIXTURE)

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
