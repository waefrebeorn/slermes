"""twin for hermes_cli/clipboard.py:_wsl_save -- PATH-shim gate.

Fake powershell.exe (the windows_save gate's fake_powershell.c) first on
PATH; WC_PS_MODE per fixture. WSL hardcodes powershell.exe -- no echo
probe, no pwsh fallback. Cups return + dest bytes + shim argv log,
which includes the full -Command script text.
"""
import os
import shutil
import subprocess
from pathlib import Path

from watercup_twin_runtime import TwinBase

_GATE = Path(__file__).resolve().parent
_BUILD = _GATE.parents[1] / "build"
_WINLIBS_GCC = "C:/winlibs/mingw64/bin/gcc.exe"
_NAMES = ("powershell.exe",) if os.name == "nt" else ("powershell",)
_SANDBOX = _BUILD / "_cwd" / (_GATE.name + "_twin")


def _ensure_shims():
    _BUILD.mkdir(parents=True, exist_ok=True)
    src = _GATE.parent / "port__hermes_cli_clipboard_py___windows_save" / "fake_powershell.c"
    cc = os.environ.get("WATERCUP_CC") or shutil.which("gcc") or shutil.which("cc")
    if not cc and os.path.exists(_WINLIBS_GCC):
        cc = _WINLIBS_GCC
    for name in _NAMES:
        exe = _BUILD / name
        if exe.exists() and src.exists() and exe.stat().st_mtime >= src.stat().st_mtime:
            continue
        if not cc:
            raise RuntimeError("no C compiler to build the powershell shim")
        subprocess.run([cc, "-O2", "-o", str(exe), str(src)],
                       check=True, capture_output=True, text=True)


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/clipboard.py"
    PY_FN = "_wsl_save"
    C_FN = "clipboard_wsl_save"

    def call(self, inp, inputs, idx=0):
        mode = inp.strip()
        _ensure_shims()
        _SANDBOX.mkdir(parents=True, exist_ok=True)
        dest = _SANDBOX / "dest.bin"
        log = _SANDBOX / "shim.log"
        for p in (dest, log):
            try:
                p.unlink()
            except OSError:
                pass
        keys = ("PATH", "WC_PS_MODE", "WC_SHIM_LOG")
        saved = {k: os.environ.get(k) for k in keys}
        old_path = saved["PATH"] or ""
        os.environ["PATH"] = str(_BUILD) + (os.pathsep + old_path if old_path else "")
        os.environ["WC_PS_MODE"] = mode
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
