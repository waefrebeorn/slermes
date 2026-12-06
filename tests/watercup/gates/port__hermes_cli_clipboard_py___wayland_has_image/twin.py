"""twin for hermes_cli/clipboard.py:_wayland_has_image -- PATH-shim gate.

Shares the fake wl-paste with the wayland_save gate. Cups return + shim
argv log. jpeg discriminates: LIVE accepts any line starting with
"image/", the old C port grepped for image/png only (through grep -q,
which could never return anything anyway).
"""
import os
import shutil
import subprocess
from pathlib import Path

from watercup_twin_runtime import TwinBase

_GATE = Path(__file__).resolve().parent
_BUILD = _GATE.parents[1] / "build"
_EXE = "wl-paste.exe" if os.name == "nt" else "wl-paste"
_SANDBOX = _BUILD / "_cwd" / "port__hermes_cli_clipboard_py___wayland_has_image_twin"


def _ensure_shim():
    exe = _BUILD / _EXE
    srcs = [_GATE.parent / "port__hermes_cli_clipboard_py___wayland_save" / "fake_wl_paste.c",
            _GATE / "fake_wl_paste.c"]
    src = next((s for s in srcs if s.exists()), None)
    if exe.exists() and (src is None or exe.stat().st_mtime >= src.stat().st_mtime):
        return exe
    if src is None:
        raise RuntimeError("fake_wl_paste.c not found for shim build")
    _BUILD.mkdir(parents=True, exist_ok=True)
    cc = "C:/winlibs/mingw64/bin/gcc.exe" if os.path.exists("C:/winlibs/mingw64/bin/gcc.exe") else None
    if not cc:
        cc = shutil.which("gcc") or shutil.which("cc")
    if not cc:
        raise RuntimeError("no C compiler to build the wl-paste shim")
    subprocess.run([cc, "-O2", "-o", str(exe), str(src)],
                   check=True, capture_output=True, text=True)
    return exe


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/clipboard.py"
    PY_FN = "_wayland_has_image"
    C_FN = "clipboard_wayland_has_image"

    def call(self, inp, inputs, idx=0):
        mode = inp.strip()
        _ensure_shim()
        _SANDBOX.mkdir(parents=True, exist_ok=True)
        log = _SANDBOX / "shim.log"
        try:
            log.unlink()
        except OSError:
            pass
        keys = ("PATH", "WC_WL_MODE", "WC_SHIM_LOG")
        saved = {k: os.environ.get(k) for k in keys}
        old_path = saved["PATH"] or ""
        os.environ["PATH"] = str(_BUILD) + (os.pathsep + old_path if old_path else "")
        os.environ["WC_WL_MODE"] = mode
        os.environ["WC_SHIM_LOG"] = str(log)
        try:
            result = self._fn()
        finally:
            for k, v in saved.items():
                if v is None:
                    os.environ.pop(k, None)
                else:
                    os.environ[k] = v
        log_desc = ";".join(log.read_text(encoding="utf-8", errors="replace").splitlines()) if log.exists() else ""
        return "r%d|%s" % (1 if result else 0, log_desc)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
