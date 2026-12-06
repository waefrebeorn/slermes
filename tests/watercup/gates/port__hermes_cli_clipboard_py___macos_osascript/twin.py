"""twin for hermes_cli/clipboard.py:_osascript.

Fixture = "osamode|script". Pack = hex(result.encode()) + argv log,
mirroring the harness byte packing of the C helper's return.
"""
import os
import shutil
import subprocess
from pathlib import Path

from watercup_twin_runtime import TwinBase

_GATE = Path(__file__).resolve().parent
_BUILD = _GATE.parents[1] / "build"
_WINLIBS_GCC = "C:/winlibs/mingw64/bin/gcc.exe"
_EXT = ".exe" if os.name == "nt" else ""
_SANDBOX = _BUILD / "_cwd" / (_GATE.name + "_twin")


def _ensure_shim():
    exe = _BUILD / ("osascript" + _EXT)
    src = _GATE.parent / "real__hermes_cli_clipboard_py__save_clipboard_image" / "fake_osascript.c"
    if exe.exists() and src.exists() and exe.stat().st_mtime >= src.stat().st_mtime:
        return exe
    _BUILD.mkdir(parents=True, exist_ok=True)
    cc = os.environ.get("WATERCUP_CC") or shutil.which("gcc") or shutil.which("cc")
    if not cc and os.path.exists(_WINLIBS_GCC):
        cc = _WINLIBS_GCC
    if not cc:
        raise RuntimeError("no C compiler to build the osascript shim")
    subprocess.run([cc, "-O2", "-o", str(exe), str(src)],
                   check=True, capture_output=True, text=True)
    return exe


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/clipboard.py"
    PY_FN = "_osascript"
    C_FN = "clipboard_macos_osascript"

    def call(self, inp, inputs, idx=0):
        osam, _, script = inp.partition("|")
        _ensure_shim()
        _SANDBOX.mkdir(parents=True, exist_ok=True)
        log = _SANDBOX / "shim.log"
        try:
            log.unlink()
        except OSError:
            pass
        keys = ("PATH", "WC_OSA_MODE", "WC_FURL_PATH", "WC_SHIM_LOG")
        saved = {k: os.environ.get(k) for k in keys}
        old_path = saved["PATH"] or ""
        os.environ["PATH"] = str(_BUILD) + (os.pathsep + old_path if old_path else "")
        os.environ["WC_OSA_MODE"] = osam
        os.environ["WC_FURL_PATH"] = "furl_src.jpg"
        os.environ["WC_SHIM_LOG"] = str(log)
        try:
            result = self._fn(script)
        finally:
            for k, v in saved.items():
                if v is None:
                    os.environ.pop(k, None)
                else:
                    os.environ[k] = v
        log_desc = ";".join(log.read_text(encoding="utf-8", errors="replace").splitlines()) if log.exists() else ""
        return "%s|%s" % (result.encode("utf-8").hex(), log_desc)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
