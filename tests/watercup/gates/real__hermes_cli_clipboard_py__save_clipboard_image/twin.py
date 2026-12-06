"""twin for hermes_cli/clipboard.py:save_clipboard_image.

Platform dispatcher: patches sys.platform + mod._is_wsl per fixture
(mirroring the harness CLIP_WC_PLATFORM/CLIP_WC_WSL env), resets the
_ps_exe cache, drives the shared fake tools via WC_*_MODE envs. Runs
inside the sandbox cwd with a RELATIVE dest ("dest.bin") like the
harness, because the macOS osascript script embeds the dest path.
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
_SANDBOX = _BUILD / "_cwd" / (_GATE.name + "_twin")
_SHIMS = _BUILD / "shims"
_EXT = ".exe" if os.name == "nt" else ""
_TOOLS = (
    ("powershell" + _EXT, "port__hermes_cli_clipboard_py___windows_save", "fake_powershell.c", _BUILD),
    ("pwsh" + _EXT, "port__hermes_cli_clipboard_py___windows_save", "fake_powershell.c", _BUILD),
    ("wl-paste" + _EXT, "port__hermes_cli_clipboard_py___wayland_save", "fake_wl_paste.c", _BUILD),
    ("xclip" + _EXT, "port__hermes_cli_clipboard_py___xclip_save", "fake_xclip.c", _BUILD),
    ("osascript" + _EXT, None, "fake_osascript.c", _BUILD),
    ("pngpaste" + _EXT, None, "fake_pngpaste.c", _BUILD),
    ("convert" + _EXT, "port__hermes_cli_clipboard_py___wayland_save", "fake_convert.c", _SHIMS),
)

# mode -> (platform, wsl, wayland, ps, wl, xclip, osa, pngpaste)
_MODES = {
    "win32-strat1": ("win32", False, False, "strat1", "png", "png", "png", "fail"),
    "win32-allfail": ("win32", False, False, "allfail", "png", "png", "png", "fail"),
    "linux-xclip": ("linux", False, False, "strat1", "png", "png", "png", "fail"),
    "linux-allfail": ("linux", False, True, "allfail", "notypes", "notarget", "png", "fail"),
    "darwin-pngpaste": ("darwin", False, False, "strat1", "png", "png", "png", "ok"),
    "darwin-osascript": ("darwin", False, False, "strat1", "png", "png", "png", "fail"),
    "darwin-osascript-fail": ("darwin", False, False, "strat1", "png", "png", "pngfail", "fail"),
    "darwin-furl": ("darwin", False, False, "strat1", "png", "png", "furl", "fail"),
}


def _ensure_shims():
    _BUILD.mkdir(parents=True, exist_ok=True)
    _SHIMS.mkdir(parents=True, exist_ok=True)
    cc = os.environ.get("WATERCUP_CC") or shutil.which("gcc") or shutil.which("cc")
    if not cc and os.path.exists(_WINLIBS_GCC):
        cc = _WINLIBS_GCC
    for exe_name, gate_dir, src_name, out_dir in _TOOLS:
        exe = out_dir / exe_name
        src = (_GATE / src_name) if gate_dir is None else (_GATE.parent / gate_dir / src_name)
        if exe.exists() and src.exists() and exe.stat().st_mtime >= src.stat().st_mtime:
            continue
        if not cc:
            raise RuntimeError("no C compiler to build the clipboard shims")
        subprocess.run([cc, "-O2", "-o", str(exe), str(src)],
                       check=True, capture_output=True, text=True)


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/clipboard.py"
    PY_FN = "save_clipboard_image"
    C_FN = "clipboard_save_clipboard_image"

    @staticmethod
    def _desc(p):
        if not p.exists():
            return "missing"
        data = p.read_bytes()
        return "empty" if not data else "hex:" + data.hex()

    def call(self, inp, inputs, idx=0):
        mode = inp.strip()
        plat, wsl, wd, psm, wlm, xcm, osam, ppm = _MODES[mode]
        _ensure_shims()
        _SANDBOX.mkdir(parents=True, exist_ok=True)
        dest = _SANDBOX / "dest.bin"
        bmp = _SANDBOX / "dest.bmp"
        log = _SANDBOX / "shim.log"
        furl = _SANDBOX / "furl_src.jpg"
        for p in (dest, bmp, log, furl):
            try:
                p.unlink()
            except OSError:
                pass
        if mode == "darwin-furl":
            furl.write_bytes(b"FFIF-WCUP")
        self._mod._ps_exe = False
        self._mod._is_wsl = lambda: wsl
        saved_platform = sys.platform
        saved_wd = os.environ.get("WAYLAND_DISPLAY")
        keys = ("PATH", "WC_PS_MODE", "WC_WL_MODE", "WC_XCLIP_MODE", "WC_OSA_MODE",
                "WC_PNGPASTE_MODE", "WC_CONVERT_MODE", "WC_FURL_PATH", "WC_SHIM_LOG")
        saved = {k: os.environ.get(k) for k in keys}
        old_path = saved["PATH"] or ""
        os.environ["PATH"] = str(_SHIMS) + os.pathsep + str(_BUILD) + (os.pathsep + old_path if old_path else "")
        os.environ["WC_PS_MODE"] = psm
        os.environ["WC_WL_MODE"] = wlm
        os.environ["WC_XCLIP_MODE"] = xcm
        os.environ["WC_OSA_MODE"] = osam
        os.environ["WC_PNGPASTE_MODE"] = ppm
        os.environ["WC_CONVERT_MODE"] = "ok"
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
            result = self._fn(Path("dest.bin"))
            dest_desc = self._desc(dest)
            bmp_desc = self._desc(bmp)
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
        _lines = log.read_text(encoding="utf-8", errors="replace").splitlines() if log.exists() else []
        while _lines and _lines[-1] == "":
            _lines.pop()
        log_desc = ";".join(_lines)
        return "r%d|d%s|b%s|%s" % (1 if result else 0, dest_desc, bmp_desc, log_desc)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
