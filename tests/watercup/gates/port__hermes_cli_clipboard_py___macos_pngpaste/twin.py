"""twin for hermes_cli/clipboard.py:_macos_pngpaste.

Fake pngpaste writes the PNG payload (ok mode) or rc1 (fail). Pack =
"dest" when LIVE returns True else "null", + dest bytes + argv log.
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
    exe = _BUILD / ("pngpaste" + _EXT)
    src = _GATE.parent / "real__hermes_cli_clipboard_py__save_clipboard_image" / "fake_pngpaste.c"
    if exe.exists() and src.exists() and exe.stat().st_mtime >= src.stat().st_mtime:
        return exe
    _BUILD.mkdir(parents=True, exist_ok=True)
    cc = os.environ.get("WATERCUP_CC") or shutil.which("gcc") or shutil.which("cc")
    if not cc and os.path.exists(_WINLIBS_GCC):
        cc = _WINLIBS_GCC
    if not cc:
        raise RuntimeError("no C compiler to build the pngpaste shim")
    subprocess.run([cc, "-O2", "-o", str(exe), str(src)],
                   check=True, capture_output=True, text=True)
    return exe


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/clipboard.py"
    PY_FN = "_macos_pngpaste"
    C_FN = "clipboard_macos_pngpaste"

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
        keys = ("PATH", "WC_PNGPASTE_MODE", "WC_SHIM_LOG")
        saved = {k: os.environ.get(k) for k in keys}
        old_path = saved["PATH"] or ""
        os.environ["PATH"] = str(_BUILD) + (os.pathsep + old_path if old_path else "")
        os.environ["WC_PNGPASTE_MODE"] = "ok" if mode == "ok" else "fail"
        os.environ["WC_SHIM_LOG"] = str(log)
        prev_cwd = os.getcwd()
        try:
            os.chdir(_SANDBOX)
            result = self._fn(Path("dest.bin"))
        finally:
            os.chdir(prev_cwd)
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
        return "%s|d%s|%s" % ("dest" if result else "null", dest_desc, log_desc)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
