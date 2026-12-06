"""twin for hermes_cli/clipboard.py:_xclip_has_image -- PATH-shim gate.

Shares the fake xclip with the xclip_save gate (built into
tests/watercup/build/ from that gate's fake_xclip.c). Cups return + shim
argv log. png_rc1 discriminates: this fn requires returncode==0, unlike
_xclip_save whose probe checks stdout only.
"""
import os
import shutil
import subprocess
from pathlib import Path

from watercup_twin_runtime import TwinBase

_GATE = Path(__file__).resolve().parent
_BUILD = _GATE.parents[1] / "build"
_WINLIBS_GCC = "C:/winlibs/mingw64/bin/gcc.exe"
_EXE = "xclip.exe" if os.name == "nt" else "xclip"
_SANDBOX = _BUILD / "_cwd" / (_GATE.name + "_twin")


def _ensure_shim():
    exe = _BUILD / _EXE
    srcs = [_GATE.parent / "port__hermes_cli_clipboard_py___xclip_save" / "fake_xclip.c",
            _GATE / "fake_xclip.c"]
    src = next((s for s in srcs if s.exists()), None)
    if exe.exists() and (src is None or exe.stat().st_mtime >= src.stat().st_mtime):
        return exe
    if src is None:
        raise RuntimeError("fake_xclip.c not found for shim build")
    _BUILD.mkdir(parents=True, exist_ok=True)
    cc = os.environ.get("WATERCUP_CC") or shutil.which("gcc") or shutil.which("cc")
    if not cc and os.path.exists(_WINLIBS_GCC):
        cc = _WINLIBS_GCC
    if not cc:
        raise RuntimeError("no C compiler to build the xclip shim")
    subprocess.run([cc, "-O2", "-o", str(exe), str(src)],
                   check=True, capture_output=True, text=True)
    return exe


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/clipboard.py"
    PY_FN = "_xclip_has_image"
    C_FN = "clipboard_xclip_has_image"

    def call(self, inp, inputs, idx=0):
        mode = inp.strip()
        _ensure_shim()
        _SANDBOX.mkdir(parents=True, exist_ok=True)
        log = _SANDBOX / "shim.log"
        try:
            log.unlink()
        except OSError:
            pass
        keys = ("PATH", "WC_XCLIP_MODE", "WC_SHIM_LOG")
        saved = {k: os.environ.get(k) for k in keys}
        old_path = saved["PATH"] or ""
        os.environ["PATH"] = str(_BUILD) + (os.pathsep + old_path if old_path else "")
        os.environ["WC_XCLIP_MODE"] = mode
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
