"""twin for hermes_cli/cli_terminal_mixin.py:CLITerminalMixin._write_osc52_clipboard.

Method gate: receiver is a bare CLITerminalMixin instance (no _app, so
_write_terminal_sequence falls back to sys.stdout, captured here).
Fixture = "envmode;hexdata" with envmode plain|tmux|screen selecting
TMUX/STY env presence. Observable = exact stdout bytes, hex-packed.
"""
import contextlib
import io
import os

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_terminal_mixin.py"
    PY_FN = "CLITerminalMixin._write_osc52_clipboard"
    C_FN = "tui_fullscreen_clipboard_copy"

    def call(self, inp, inputs, idx=0):
        envmode, _, hexdata = inp.partition(";")
        data = bytes.fromhex(hexdata)
        recv = object.__new__(self._mod.CLITerminalMixin)
        recv._app = None
        saved = {k: os.environ.get(k) for k in ("TMUX", "STY")}
        os.environ["TMUX"] = "1" if envmode == "tmux" else ""
        os.environ["STY"] = "1" if envmode == "screen" else ""
        buf = io.StringIO()
        try:
            with contextlib.redirect_stdout(buf):
                recv._write_osc52_clipboard(data.decode("utf-8"))
        finally:
            for k, v in saved.items():
                if v is None:
                    os.environ.pop(k, None)
                else:
                    os.environ[k] = v
        return buf.getvalue().encode("utf-8").hex()

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
