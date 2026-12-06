"""twin for hermes_cli/clipboard.py:has_clipboard_image.

Platform dispatcher: patches sys.platform + mod._is_wsl per fixture
(mirroring harness CLIP_WC_PLATFORM/CLIP_WC_WSL), resets _ps_exe cache,
drives fake probe tools via WC_*_MODE. Runs in sandbox cwd so the
relative furl_src.jpg fixture resolves like the harness's.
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
    ("xclip" + _EXT, "port__hermes_cli_clipboard_py___xclip_save", "fake_xclip.c"),
    ("osascript" + _EXT, "real__hermes_cli_clipboard_py__save_clipboard_image", "fake_osascript.c"),
)

# mode -> (platform, wayland, ps, wl, xclip, osa)
_MODES = {
    "win32-has1": ("win32", False, "has1", "notypes", "notarget", "none"),
    "win32-hasnone": ("win32", False, "hasnone", "notypes", "notarget", "none"),
    "linux-wayland": ("linux", True, "hasnone", "png", "notarget", "none"),
    "linux-xclip": ("linux", False, "hasnone", "notypes", "png", "none"),
    "linux-none": ("linux", True, "hasnone", "notypes", "notarget", "none"),
    "darwin-png": ("darwin", False, "hasnone", "notypes", "notarget", "png"),
    "darwin-furl-missing": ("darwin", False, "hasnone", "notypes", "notarget", "furl"),
    "darwin-furl-present": ("darwin", False, "hasnone", "notypes", "notarget", "furl"),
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
    PY_FN = "has_clipboard_image"
    C_FN = "clipboard_has_clipboard_image"

    def call(self, inp, inputs, idx=0):
        mode = inp.strip()
        plat, wd, psm, wlm, xcm, osam = _MODES[mode]
        _ensure_shims()
        _SANDBOX.mkdir(parents=True, exist_ok=True)
        log = _SANDBOX / "shim.log"
        furl = _SANDBOX / "furl_src.jpg"
        for p in (log, furl):
            try:
                p.unlink()
            except OSError:
                pass
        if mode == "darwin-furl-present":
            furl.write_bytes(b"FFIF-WCUP")
        self._mod._ps_exe = False
        self._mod._is_wsl = lambda: False
        saved_platform = sys.platform
        saved_wd = os.environ.get("WAYLAND_DISPLAY")
        keys = ("PATH", "WC_PS_MODE", "WC_WL_MODE", "WC_XCLIP_MODE", "WC_OSA_MODE", "WC_FURL_PATH", "WC_SHIM_LOG")
        saved = {k: os.environ.get(k) for k in keys}
        old_path = saved["PATH"] or ""
        os.environ["PATH"] = str(_BUILD) + (os.pathsep + old_path if old_path else "")
        os.environ["WC_PS_MODE"] = psm
        os.environ["WC_WL_MODE"] = wlm
        os.environ["WC_XCLIP_MODE"] = xcm
        os.environ["WC_OSA_MODE"] = osam
        os.environ["WC_FURL_PATH"] = "furl_src.jpg"
        os.environ["WC_SHIM_LOG"] = str(log)
        if wd:
            os.environ["WAYLAND_DISPLAY"] = ":1"
        else:
            os.environ.pop("WAYLAND_DISPLAY", None)
        sys.platform = plat
        prev_cwd = os.getcwd()
        try:
            os.chdir(_SANDBOX)
            result = self._fn()
        finally:
            os.chdir(prev_cwd)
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
