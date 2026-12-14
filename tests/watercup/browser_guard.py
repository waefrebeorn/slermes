#!/usr/bin/env python3
"""
Browser guard for watercup tests.

Patches all browser-spawn paths so importing LIVE Python modules during
watercup runs can never launch a real browser (Chrome, Chromium, Edge,
Brave, etc.). This prevents the 15+ Chrome window explosion that happened
when 22,000 gates imported modules with browser-debug-launch side effects.

Import this module BEFORE any watercup twin imports:
    import tests.watercup.browser_guard  # noqa: F401

Or set WATERCUP_NO_BROWSER=1 in the environment before running wc_run.py /
wc_run_parallel.py (already done in those runners).

WHY THE MODULE PATCHES ARE LAZY
-------------------------------
Importing hermes_cli.browser_connect, tools.browser_tool and
tools.browser_use_cli to overwrite four attributes cost 128ms of cumulative
import time in EVERY gate-runner process (measured with -X importtime), whether
or not the gate ever touched a browser. Across the fleet that is minutes of CPU
spent importing modules whose only purpose is to replace a name before anyone can
call it.

A meta-path loader wrapper does the same thing at the moment of import: the
module imports normally and the patch is applied inside exec_module, before the
importing statement returns. No caller can observe the unpatched function, and a
gate that never imports those modules pays nothing.
"""
import importlib.abc
import importlib.util
import os
import subprocess
import sys


def _patch_browser_connect(module):
    def _guarded_launch(port=9222, system=None):
        result = module.ChromeDebugLaunch()
        result.attempts.append(
            module.LaunchAttempt(
                binary="killswitch",
                state="disabled-via-browser-guard",
            )
        )
        return result

    module.launch_chrome_debug = _guarded_launch
    module.try_launch_chrome_debug = lambda port=9222, system=None: False


def _patch_browser_tool(module):
    module._real_profile_cdp = lambda: (None, "browser-guard-active")


def _patch_browser_use_cli(module):
    module._resolve_real_profile_cdp = lambda env, force_local=False: None


_LAZY_PATCHES = {
    "hermes_cli.browser_connect": _patch_browser_connect,
    "tools.browser_tool": _patch_browser_tool,
    "tools.browser_use_cli": _patch_browser_use_cli,
}


class _PatchOnLoad(importlib.abc.Loader):
    """Wrap a real loader and apply a patch the instant the module finishes."""

    def __init__(self, inner, patch):
        self._inner = inner
        self._patch = patch

    def create_module(self, spec):
        create = getattr(self._inner, "create_module", None)
        return create(spec) if create else None

    def exec_module(self, module):
        self._inner.exec_module(module)
        try:
            self._patch(module)
        except Exception:  # a missing attribute must never break the import
            pass


class _Finder(importlib.abc.MetaPathFinder):
    def __init__(self, targets):
        self._targets = dict(targets)

    def find_spec(self, fullname, path=None, target=None):
        patch = self._targets.pop(fullname, None)
        if patch is None:
            return None
        spec = importlib.util.find_spec(fullname)
        if spec is None or spec.loader is None:
            return None
        spec.loader = _PatchOnLoad(spec.loader, patch)
        return spec


def _install_lazy_module_patches():
    """Patch the browser modules when they are imported, not now."""
    # A module already in sys.modules is patched immediately: the lazy path must
    # never leave a loaded module unpatched.
    for name, patch in list(_LAZY_PATCHES.items()):
        mod = sys.modules.get(name)
        if mod is not None:
            try:
                patch(mod)
            except Exception:
                pass
            _LAZY_PATCHES.pop(name, None)
    if _LAZY_PATCHES and not any(isinstance(f, _Finder) for f in sys.meta_path):
        sys.meta_path.insert(0, _Finder(_LAZY_PATCHES))


def _install_browser_guard():
    """Install no-op stubs for all browser-spawn entry points."""

    # --- 1. hermes_cli.browser_connect.launch_chrome_debug ----------------
    # --- 3. tools.browser_tool._real_profile_cdp --------------------------
    # --- 4. tools.browser_use_cli._resolve_real_profile_cdp ---------------
    # Applied lazily -- see the module docstring. The guarantee is the same:
    # the name is replaced before the importing statement returns.
    _install_lazy_module_patches()

    # --- 2. webbrowser.open (OAuth/auth flows) --------------------------
    try:
        import webbrowser

        def _guarded_open(url, new=0, autoraise=True):
            return False

        webbrowser.open = _guarded_open
        webbrowser.open_new = lambda url: False
        webbrowser.open_new_tab = lambda url: False
    except Exception:
        pass

    # --- 5. subprocess.Popen for known browser binaries ----------------
    _BROWSER_BINARIES = {
        "google-chrome",
        "google-chrome-stable",
        "chromium",
        "chromium-browser",
        "chrome",
        "brave",
        "brave-browser",
        "brave-browser-stable",
        "brave-origin",
        "brave-origin-nightly",
        "microsoft-edge",
        "microsoft-edge-stable",
        "msedge",
    }

    _orig_popen = subprocess.Popen

    class _GuardedPopen(_orig_popen):
        def __init__(self, args, **kwargs):
            if args:
                cmd = args[0] if isinstance(args, list) else args
                base = os.path.basename(cmd) if isinstance(cmd, str) else ""
                name = base.lower().replace(".exe", "")
                if name in _BROWSER_BINARIES:
                    raise OSError(
                        f"browser-guard: blocked Popen({base!r}) "
                        f"during watercup run"
                    )
            super().__init__(args, **kwargs)

    subprocess.Popen = _GuardedPopen


if os.environ.get("WATERCUP_NO_BROWSER"):
    _install_browser_guard()
