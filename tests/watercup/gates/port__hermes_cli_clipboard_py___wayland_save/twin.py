"""twin for hermes_cli/clipboard.py:_wayland_save -- PATH-shim gate.

Two fake tools on PATH (wl-paste, convert; built from fake_wl_paste.c /
fake_convert.c into tests/watercup/build/). Cups return + dest bytes +
dest.bmp state + combined argv log. jpeg-noconvert sets
WC_CONVERT_MODE=fail. The LIVE _convert_to_png tries Pillow first; on the
fake JPEG bytes Pillow either is absent (ImportError) or raises on open,
and both paths fall through to the same ImageMagick convert leg the C
port implements -- so both sides convert through the fake convert.
"""
import os
import shutil
import subprocess
from pathlib import Path

from watercup_twin_runtime import TwinBase

_GATE = Path(__file__).resolve().parent
_BUILD = _GATE.parents[1] / "build"
_WINLIBS_GCC = "C:/winlibs/mingw64/bin/gcc.exe"
_SANDBOX = _BUILD / "_cwd" / (_GATE.name + "_twin")
_TOOLS = (("wl-paste.exe" if os.name == "nt" else "wl-paste", "fake_wl_paste.c"),
          ("shims/convert.exe" if os.name == "nt" else "shims/convert", "fake_convert.c"))


def _ensure_shims():
    _BUILD.mkdir(parents=True, exist_ok=True)
    cc = os.environ.get("WATERCUP_CC") or shutil.which("gcc") or shutil.which("cc")
    if not cc and os.path.exists(_WINLIBS_GCC):
        cc = _WINLIBS_GCC
    for exe_name, src_name in _TOOLS:
        exe = _BUILD / exe_name
        exe.parent.mkdir(parents=True, exist_ok=True)
        src = _GATE / src_name
        if exe.exists() and src.exists() and exe.stat().st_mtime >= src.stat().st_mtime:
            continue
        if not cc:
            raise RuntimeError("no C compiler to build the clipboard shims")
        subprocess.run([cc, "-O2", "-o", str(exe), str(src)],
                       check=True, capture_output=True, text=True)


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/clipboard.py"
    PY_FN = "_wayland_save"
    C_FN = "clipboard_wayland_save"

    @staticmethod
    def _desc(p):
        if not p.exists():
            return "missing"
        data = p.read_bytes()
        return "empty" if not data else "hex:" + data.hex()

    def call(self, inp, inputs, idx=0):
        mode = inp.strip()
        _ensure_shims()
        _SANDBOX.mkdir(parents=True, exist_ok=True)
        dest = _SANDBOX / "dest.bin"
        bmp = _SANDBOX / "dest.bmp"
        log = _SANDBOX / "shim.log"
        for p in (dest, bmp, log):
            try:
                p.unlink()
            except OSError:
                pass
        keys = ("PATH", "WC_WL_MODE", "WC_CONVERT_MODE", "WC_SHIM_LOG")
        saved = {k: os.environ.get(k) for k in keys}
        old_path = saved["PATH"] or ""
        os.environ["PATH"] = str(_BUILD / "shims") + os.pathsep + str(_BUILD) + (os.pathsep + old_path if old_path else "")
        os.environ["WC_WL_MODE"] = mode
        os.environ["WC_CONVERT_MODE"] = "fail" if mode == "jpeg-noconvert" else "ok"
        os.environ["WC_SHIM_LOG"] = str(log)
        try:
            result = self._fn(dest)
        finally:
            for k, v in saved.items():
                if v is None:
                    os.environ.pop(k, None)
                else:
                    os.environ[k] = v
        log_desc = ";".join(log.read_text(encoding="utf-8", errors="replace").splitlines()) if log.exists() else ""
        return "r%d|d%s|b%s|%s" % (1 if result else 0, self._desc(dest), self._desc(bmp), log_desc)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
