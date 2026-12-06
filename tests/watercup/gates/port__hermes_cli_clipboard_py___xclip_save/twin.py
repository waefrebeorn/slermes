"""twin for hermes_cli/clipboard.py:_xclip_save -- PATH-shim gate.

The reference shells out to xclip, so its real output is the argv and
payload handed to the tool. A bare bool is constant False on a host with
no xclip and the old gate proved nothing. This twin builds the fake
xclip (fake_xclip.c -> tests/watercup/build/, a real .exe on Windows --
CreateProcess cannot run a .bat), puts that dir first on PATH, drives it
with WC_XCLIP_MODE per fixture, and cups return + dest bytes + shim argv
log -- the same packing the C harness cups.
"""
import os
import shutil
import subprocess
from pathlib import Path

from watercup_twin_runtime import TwinBase

_GATE = Path(__file__).resolve().parent
_BUILD = _GATE.parents[1] / "build"
_EXE = "xclip.exe" if os.name == "nt" else "xclip"
_SANDBOX = _BUILD / "_cwd" / "port__hermes_cli_clipboard_py___xclip_save_twin"


def _ensure_shim():
    exe = _BUILD / _EXE
    src = _GATE / "fake_xclip.c"
    if exe.exists() and src.exists() and exe.stat().st_mtime >= src.stat().st_mtime:
        return exe
    _BUILD.mkdir(parents=True, exist_ok=True)
    cc = None
    if os.path.exists("C:/winlibs/mingw64/bin/gcc.exe"):
        cc = "C:/winlibs/mingw64/bin/gcc.exe"
    if not cc:
        cc = shutil.which("gcc") or shutil.which("cc")
    if not cc:
        raise RuntimeError("no C compiler to build the xclip shim")
    subprocess.run([cc, "-O2", "-o", str(exe), str(src)],
                   check=True, capture_output=True, text=True)
    return exe


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/clipboard.py"
    PY_FN = "_xclip_save"
    C_FN = "clipboard_xclip_save"

    def call(self, inp, inputs, idx=0):
        mode = inp.strip()
        _ensure_shim()
        _SANDBOX.mkdir(parents=True, exist_ok=True)
        dest = _SANDBOX / "dest.bin"
        log = _SANDBOX / "shim.log"
        for p in (dest, log):
            try:
                p.unlink()
            except OSError:
                pass
        keys = ("PATH", "WC_XCLIP_MODE", "WC_SHIM_LOG")
        saved = {k: os.environ.get(k) for k in keys}
        old_path = saved["PATH"] or ""
        os.environ["PATH"] = str(_BUILD) + (os.pathsep + old_path if old_path else "")
        os.environ["WC_XCLIP_MODE"] = mode
        os.environ["WC_SHIM_LOG"] = str(log)
        try:
            result = self._fn(dest)
        finally:
            for k, v in saved.items():
                if v is None:
                    os.environ.pop(k, None)
                else:
                    os.environ[k] = v
        if dest.exists():
            data = dest.read_bytes()
            dest_desc = "empty" if not data else "hex:" + data.hex()
        else:
            dest_desc = "missing"
        log_desc = ";".join(log.read_text(encoding="utf-8", errors="replace").splitlines()) if log.exists() else ""
        return "r%d|d%s|%s" % (1 if result else 0, dest_desc, log_desc)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
