"""twin for hermes_cli/clipboard.py:write_clipboard_text.

Patches sys.platform + mod._is_wsl per fixture (mirroring harness
CLIP_WC_PLATFORM/CLIP_WC_WSL env), drives the same fake tools via
WC_*_MODE envs. Cups return + shared argv/stdin log.
"""
import os
import shutil
import subprocess
import sys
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
    ("wl-paste" + _EXT, "port__hermes_cli_clipboard_py___wayland_save", "fake_wl_paste.c"),
    ("wl-copy" + _EXT, None, "fake_wl_copy.c"),
    ("xclip" + _EXT, "port__hermes_cli_clipboard_py___xclip_save", "fake_xclip.c"),
    ("pbcopy" + _EXT, None, "fake_pbcopy.c"),
    ("xsel" + _EXT, None, "fake_xsel.c"),
)

# mode -> (platform, wsl, wayland, ps, wl, xclip, pbcopy, wlcopy, xsel)
_MODES = {
    "darwin-ok": ("darwin", False, False, "ok", "png", "png", "ok", "ok", "ok"),
    "darwin-fail": ("darwin", False, False, "ok", "png", "png", "fail", "ok", "ok"),
    "win32-ok": ("win32", False, False, "ok", "png", "png", "ok", "ok", "ok"),
    "win32-fail": ("win32", False, False, "write-fail", "png", "png", "ok", "ok", "ok"),
    "linux-wsl": ("linux", True, False, "ok", "png", "png", "ok", "ok", "ok"),
    "linux-wayland": ("linux", False, True, "ok", "png", "png", "ok", "ok", "ok"),
    "linux-wayland-fail-xclip": ("linux", False, True, "ok", "png", "png", "ok", "fail", "ok"),
    "linux-allfail": ("linux", False, False, "ok", "png", "textfail", "ok", "ok", "fail"),
}


def _ensure_shims():
    _BUILD.mkdir(parents=True, exist_ok=True)
    cc = os.environ.get("WATERCUP_CC") or shutil.which("gcc") or shutil.which("cc")
    if not cc and os.path.exists(_WINLIBS_GCC):
        cc = _WINLIBS_GCC
    for exe_name, gate_dir, src_name in _TOOLS:
        exe = _BUILD / exe_name
        src = (_GATE / src_name) if gate_dir is None else (_GATE.parent / gate_dir / src_name)
        if exe.exists() and src.exists() and exe.stat().st_mtime >= src.stat().st_mtime:
            continue
        if not cc:
            raise RuntimeError("no C compiler to build the clipboard shims")
        subprocess.run([cc, "-O2", "-o", str(exe), str(src)],
                       check=True, capture_output=True, text=True)


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/clipboard.py"
    PY_FN = "write_clipboard_text"
    C_FN = "clipboard_write_clipboard_text"

    def call(self, inp, inputs, idx=0):
        mode = inp.strip()
        plat, wsl, wd, psm, wlm, xcm, pbm, wlcm, xsm = _MODES[mode]
        _ensure_shims()
        _SANDBOX.mkdir(parents=True, exist_ok=True)
        log = _SANDBOX / "shim.log"
        try:
            log.unlink()
        except OSError:
            pass
        self._mod._is_wsl = lambda: wsl
        saved_platform = sys.platform
        saved_wd = os.environ.get("WAYLAND_DISPLAY")
        keys = ("PATH", "WC_PS_MODE", "WC_WL_MODE", "WC_XCLIP_MODE", "WC_PBCOPY_MODE",
                "WC_WLCOPY_MODE", "WC_XSEL_MODE", "WC_SHIM_LOG")
        saved = {k: os.environ.get(k) for k in keys}
        old_path = saved["PATH"] or ""
        os.environ["PATH"] = str(_BUILD) + (os.pathsep + old_path if old_path else "")
        os.environ["WC_PS_MODE"] = psm
        os.environ["WC_WL_MODE"] = wlm
        os.environ["WC_XCLIP_MODE"] = xcm
        os.environ["WC_PBCOPY_MODE"] = pbm
        os.environ["WC_WLCOPY_MODE"] = wlcm
        os.environ["WC_XSEL_MODE"] = xsm
        os.environ["WC_SHIM_LOG"] = str(log)
        if wd:
            os.environ["WAYLAND_DISPLAY"] = ":1"
        else:
            os.environ.pop("WAYLAND_DISPLAY", None)
        sys.platform = plat
        try:
            result = self._fn("hello")
        finally:
            sys.platform = saved_platform
            if saved_wd is None:
                os.environ.pop("WAYLAND_DISPLAY", None)
            else:
                os.environ["WAYLAND_DISPLAY"] = saved_wd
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
