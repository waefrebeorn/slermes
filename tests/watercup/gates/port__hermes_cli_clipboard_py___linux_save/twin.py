"""twin for hermes_cli/clipboard.py:_linux_save -- PATH-shim dispatcher gate.

All three backends' fake tools share one PATH and one argv log. The
mode selects: _is_wsl (patched on the module, mirroring the harness's
clipboard_linux_set_wsl_override), WAYLAND_DISPLAY presence, and each
tool's WC_*_MODE. Cups return + dest bytes + the combined argv log, so
backend ORDER and short-circuiting are observable: a successful early
backend must leave no trace of the later ones.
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
_TOOLS = (("powershell.exe" if os.name == "nt" else "powershell", "port__hermes_cli_clipboard_py___windows_save", "fake_powershell.c"),
          ("wl-paste.exe" if os.name == "nt" else "wl-paste", "port__hermes_cli_clipboard_py___wayland_save", "fake_wl_paste.c"),
          ("xclip.exe" if os.name == "nt" else "xclip", "port__hermes_cli_clipboard_py___xclip_save", "fake_xclip.c"))

# mode -> (is_wsl, wayland_display, WC_PS_MODE, WC_WL_MODE, WC_XCLIP_MODE)
_MODES = {
    "wsl-ok": (True, False, "strat1", "png", "png"),
    "wsl-fail-xclip": (True, False, "allfail", "png", "png"),
    "wsl-fail-wayland": (True, True, "allfail", "png", "png"),
    "wayland-ok": (False, True, "strat1", "png", "png"),
    "wayland-fail-xclip": (False, True, "strat1", "notypes", "png"),
    "xclip-only": (False, False, "strat1", "png", "png"),
    "allfail": (False, True, "allfail", "notypes", "notarget"),
}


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
            raise RuntimeError("no C compiler to build the clipboard shims")
        subprocess.run([cc, "-O2", "-o", str(exe), str(src)],
                       check=True, capture_output=True, text=True)


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/clipboard.py"
    PY_FN = "_linux_save"
    C_FN = "clipboard_linux_save"

    def call(self, inp, inputs, idx=0):
        mode = inp.strip()
        wsl, wd, psm, wlm, xcm = _MODES[mode]
        _ensure_shims()
        _SANDBOX.mkdir(parents=True, exist_ok=True)
        dest = _SANDBOX / "dest.bin"
        log = _SANDBOX / "shim.log"
        for p in (dest, log):
            try:
                p.unlink()
            except OSError:
                pass
        self._mod._is_wsl = lambda: wsl
        keys = ("PATH", "WC_PS_MODE", "WC_WL_MODE", "WC_XCLIP_MODE", "WC_SHIM_LOG", "WAYLAND_DISPLAY")
        saved = {k: os.environ.get(k) for k in keys}
        old_path = saved["PATH"] or ""
        os.environ["PATH"] = str(_BUILD) + (os.pathsep + old_path if old_path else "")
        os.environ["WC_PS_MODE"] = psm
        os.environ["WC_WL_MODE"] = wlm
        os.environ["WC_XCLIP_MODE"] = xcm
        os.environ["WC_SHIM_LOG"] = str(log)
        if wd:
            os.environ["WAYLAND_DISPLAY"] = ":1"
        else:
            os.environ.pop("WAYLAND_DISPLAY", None)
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
