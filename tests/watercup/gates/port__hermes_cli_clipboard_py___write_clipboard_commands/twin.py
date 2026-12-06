"""twin for hermes_cli/clipboard.py:_write_clipboard_commands.

Fixture = "platform;wsl;wayland;hexdata" (hex transport:
raw non-ASCII argv is mangled in transit on Windows). Patches sys.platform and
mod._is_wsl to the fixture values (mirroring the harness's
CLIP_WC_PLATFORM/CLIP_WC_WSL env), sets WAYLAND_DISPLAY, calls LIVE
with the UTF-8 bytes, and packs [(argv, use_stdin)] as JSON with the
same separators the C port emits. use_stdin mirrors LIVE kwargs:
pipe entries carry {"input": data}, PowerShell entries DEVNULL stdin.
"""
import json
import os
import sys

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/clipboard.py"
    PY_FN = "_write_clipboard_commands"
    C_FN = "clipboard_write_clipboard_commands"

    def call(self, inp, inputs, idx=0):
        platform, wsl, wayland, data = inp.split(";", 3)
        saved_platform = sys.platform
        saved_wd = os.environ.get("WAYLAND_DISPLAY")
        sys.platform = platform
        self._mod._is_wsl = lambda: wsl == "1"
        if wayland == "1":
            os.environ["WAYLAND_DISPLAY"] = ":1"
        else:
            os.environ.pop("WAYLAND_DISPLAY", None)
        try:
            result = self._fn(bytes.fromhex(data))
        finally:
            sys.platform = saved_platform
            if saved_wd is None:
                os.environ.pop("WAYLAND_DISPLAY", None)
            else:
                os.environ["WAYLAND_DISPLAY"] = saved_wd
        packed = [[argv, "input" in kw] for argv, kw in result]
        return json.dumps(packed)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
