"""twin for hermes_cli/clipboard.py:_windows_has_image -- PATH-shim gate (probe leg).

Shares fake_powershell.c with the windows_save gate. Cups return + shim
argv log, which includes the full -Command check scripts (byte-identical
to LIVE _PS_IMAGE_STRATEGIES check legs). Modes: has1/has2/has3 select
which strategy first answers True; hasnone answers False everywhere.
The module-level _ps_exe cache is reset per fixture (the harness
resets the C cache the same way).
"""
import os
import shutil
import subprocess
from pathlib import Path

from watercup_twin_runtime import TwinBase

_GATE = Path(__file__).resolve().parent
_BUILD = _GATE.parents[1] / "build"
_NAMES = ("powershell.exe", "pwsh.exe") if os.name == "nt" else ("powershell", "pwsh")
_SANDBOX = _BUILD / "_cwd" / "port__hermes_cli_clipboard_py___windows_has_image_twin"


def _ensure_shims():
    _BUILD.mkdir(parents=True, exist_ok=True)
    src = _GATE.parent / "port__hermes_cli_clipboard_py___windows_save" / "fake_powershell.c"
    cc = "C:/winlibs/mingw64/bin/gcc.exe" if os.path.exists("C:/winlibs/mingw64/bin/gcc.exe") else None
    if not cc:
        cc = shutil.which("gcc") or shutil.which("cc")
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
    PY_FN = "_windows_has_image"
    C_FN = "clipboard_windows_has_image"

    def call(self, inp, inputs, idx=0):
        mode = inp.strip()
        _ensure_shims()
        _SANDBOX.mkdir(parents=True, exist_ok=True)
        log = _SANDBOX / "shim.log"
        try:
            log.unlink()
        except OSError:
            pass
        self._mod._ps_exe = False
        keys = ("PATH", "WC_PS_MODE", "WC_SHIM_LOG")
        saved = {k: os.environ.get(k) for k in keys}
        old_path = saved["PATH"] or ""
        os.environ["PATH"] = str(_BUILD) + (os.pathsep + old_path if old_path else "")
        os.environ["WC_PS_MODE"] = mode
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
