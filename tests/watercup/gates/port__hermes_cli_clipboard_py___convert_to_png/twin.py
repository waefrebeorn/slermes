"""twin for hermes_cli/clipboard.py:_convert_to_png.

LIVE tries Pillow first; every fixture here makes Pillow raise (invalid
JPEG bytes, truncated PNG signature, empty, missing), so both sides
take the ImageMagick convert leg. The fake convert lives in
build/shims/ (wayland_save gate's fake_convert.c, self-built by the
harness). On Windows both LIVE (CreateProcess) and the port
(SearchPathA) resolve "convert" to System32's NTFS convert.exe before
PATH, so the leg fails and dest is restored identically.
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
_SHIMS = _BUILD / "shims"
_EXE = "convert.exe" if os.name == "nt" else "convert"
_CONTENTS = {
    "jpeg": b"FFIF-WCUP",
    "sigonly": bytes([0x89]) + b"PNG\r\n\x1a\n",
    "empty": b"",
}


def _ensure_shim():
    exe = _SHIMS / _EXE
    src = _GATE.parent / "port__hermes_cli_clipboard_py___wayland_save" / "fake_convert.c"
    if exe.exists() and src.exists() and exe.stat().st_mtime >= src.stat().st_mtime:
        return exe
    _SHIMS.mkdir(parents=True, exist_ok=True)
    cc = os.environ.get("WATERCUP_CC") or shutil.which("gcc") or shutil.which("cc")
    if not cc and os.path.exists(_WINLIBS_GCC):
        cc = _WINLIBS_GCC
    if not cc:
        raise RuntimeError("no C compiler to build the convert shim")
    subprocess.run([cc, "-O2", "-o", str(exe), str(src)],
                   check=True, capture_output=True, text=True)
    return exe


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/clipboard.py"
    PY_FN = "_convert_to_png"
    C_FN = "clipboard_convert_to_png"

    @staticmethod
    def _desc(p):
        if not p.exists():
            return "missing"
        data = p.read_bytes()
        return "empty" if not data else "hex:" + data.hex()

    def call(self, inp, inputs, idx=0):
        mode = inp.strip()
        _ensure_shim()
        _SANDBOX.mkdir(parents=True, exist_ok=True)
        dest = _SANDBOX / "dest.bin"
        bmp = _SANDBOX / "dest.bmp"
        log = _SANDBOX / "shim.log"
        for p in (dest, bmp, log):
            try:
                p.unlink()
            except OSError:
                pass
        kind = mode.split("-")[0]
        if kind != "missing":
            dest.write_bytes(_CONTENTS[kind])
        keys = ("PATH", "WC_CONVERT_MODE", "WC_SHIM_LOG")
        saved = {k: os.environ.get(k) for k in keys}
        old_path = saved["PATH"] or ""
        os.environ["PATH"] = str(_SHIMS) + os.pathsep + str(_BUILD) + (os.pathsep + old_path if old_path else "")
        os.environ["WC_CONVERT_MODE"] = "fail" if mode.endswith("-fail") else "ok"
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
