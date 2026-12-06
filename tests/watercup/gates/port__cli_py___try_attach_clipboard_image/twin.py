"""twin for hermes_cli/cli_terminal_mixin.py:CLITerminalMixin._try_attach_clipboard_image.

Method gate: bare receiver (counter 0, no attachments), sys.platform
patched to win32, get_hermes_home patched to "." (relative, matching
the harness SLERMES_HOME=.), cli.datetime patched to a fixed clock.
Pack = return|counter|attached_len|dest bytes|argv log -- timestamps
in filenames deliberately excluded (both clocks legitimately differ).
"""
import os
import shutil
import subprocess
import sys
from datetime import datetime as _RealDT
from pathlib import Path

from watercup_twin_runtime import TwinBase

_GATE = Path(__file__).resolve().parent
_BUILD = _GATE.parents[1] / "build"
_WINLIBS_GCC = "C:/winlibs/mingw64/bin/gcc.exe"
_EXT = ".exe" if os.name == "nt" else ""
_SANDBOX = _BUILD / "_cwd" / (_GATE.name + "_twin")
_TOOLS = (
    ("powershell" + _EXT, "port__hermes_cli_clipboard_py___windows_save", "fake_powershell.c"),
    ("pwsh" + _EXT, "port__hermes_cli_clipboard_py___windows_save", "fake_powershell.c"),
)


class _FakeDatetime:
    @staticmethod
    def now():
        return _RealDT(2026, 1, 2, 3, 4, 5)


def _ensure_shims():
    _BUILD.mkdir(parents=True, exist_ok=True)
    cc = os.environ.get("WATERCUP_CC") or shutil.which("gcc") or shutil.which("cc")
    if not cc and os.path.exists(_WINLIBS_GCC):
        cc = _WINLIBS_GCC
    for exe_name, gate_dir, src_name in _TOOLS:
        exe = _BUILD / exe_name
        src = _GATE.parent / gate_dir / src_name
        if exe.exists() and src.exists() and exe.stat().st_mtime >= src.stat().st_mtime:
            continue
        if not cc:
            raise RuntimeError("no C compiler to build the powershell shim")
        subprocess.run([cc, "-O2", "-o", str(exe), str(src)],
                       check=True, capture_output=True, text=True)


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_terminal_mixin.py"
    PY_FN = "CLITerminalMixin._try_attach_clipboard_image"
    C_FN = "try_attach_clipboard_image"

    def call(self, inp, inputs, idx=0):
        mode = inp.strip()
        _ensure_shims()
        _SANDBOX.mkdir(parents=True, exist_ok=True)
        (_SANDBOX / "images").mkdir(exist_ok=True)
        log = _SANDBOX / "shim.log"
        try:
            log.unlink()
        except OSError:
            pass
        recv = object.__new__(self._mod.CLITerminalMixin)
        recv._image_counter = 0
        recv._attached_images = []
        # _ps_exe lives in hermes_cli.clipboard (not the mixin module):
        # reset there so each fixture re-probes, mirroring the harness's
        # clipboard_reset_ps_exe_cache().
        import hermes_cli.clipboard as _cb
        _cb._ps_exe = False
        saved_platform = sys.platform
        saved_home = self._mod.get_hermes_home
        self._mod.get_hermes_home = lambda: Path(".")
        import cli as _cli_mod
        saved_dt = _cli_mod.datetime
        _cli_mod.datetime = _FakeDatetime
        keys = ("PATH", "WC_PS_MODE", "WC_SHIM_LOG")
        saved = {k: os.environ.get(k) for k in keys}
        old_path = saved["PATH"] or ""
        os.environ["PATH"] = str(_BUILD) + (os.pathsep + old_path if old_path else "")
        os.environ["WC_PS_MODE"] = mode
        os.environ["WC_SHIM_LOG"] = str(log)
        sys.platform = "win32"
        prev_cwd = os.getcwd()
        try:
            os.chdir(_SANDBOX)
            result = recv._try_attach_clipboard_image()
            counter = recv._image_counter
            attached = list(recv._attached_images)
        finally:
            os.chdir(prev_cwd)
            sys.platform = saved_platform
            self._mod.get_hermes_home = saved_home
            _cli_mod.datetime = saved_dt
            for k, v in saved.items():
                if v is None:
                    os.environ.pop(k, None)
                else:
                    os.environ[k] = v
        if attached:
            data = (_SANDBOX / attached[0]).read_bytes() if not os.path.isabs(str(attached[0])) else Path(attached[0]).read_bytes()
            dest_desc = "empty" if not data else "hex:" + data.hex()
        else:
            dest_desc = "none"
        log_desc = ";".join(log.read_text(encoding="utf-8", errors="replace").splitlines()) if log.exists() else ""
        return "r%d|c%d|n%d|d%s|%s" % (1 if result else 0, counter, len(attached), dest_desc, log_desc)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
