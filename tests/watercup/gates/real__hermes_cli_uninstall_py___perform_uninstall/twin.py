"""twin for hermes_cli/uninstall.py:_perform_uninstall."""
import io
import json
import logging
import os
import queue
import re
import sqlite3
import sys
import tempfile
import threading
import time
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/uninstall.py"
    PY_FN = "_perform_uninstall"
    C_FN = "_perform_uninstall"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-perf-"))
            proot = d / "root"
            proot.mkdir(parents=True)
            home = d / "home"
            home.mkdir(parents=True)
            flags = {"gw": False, "rmtree": [], "home_removed": False}
            saved_gui = sys.modules.get("hermes_cli.gui_uninstall")
            fake_gui = types.ModuleType("hermes_cli.gui_uninstall")
            fake_gui.uninstall_gui = lambda home, remove_userdata=False: True
            fake_gui.desktop_userdata_dir = lambda: Path("/nonexistent-userdata-xyz")
            _SENT = object()
            patches = {"uninstall_gateway_service": lambda: flags.__setitem__("gw", True) or False, "remove_path_from_shell_configs": lambda: [], "remove_path_from_windows_registry": lambda *a, **k: [], "remove_hermes_env_vars_windows": lambda: [], "remove_wrapper_script": lambda: [], "remove_windows_bin_launchers": lambda: [], "remove_node_symlinks": lambda h: [], "remove_desktop_app_leftovers": lambda **k: [], "_rmtree_step": lambda p, **k: flags["rmtree"].append(str(p)) or True, "remove_legacy_runtime_trees": lambda h: [], "_is_windows": lambda: False, "_remove_home": lambda h, remove_profiles: flags.__setitem__("home_removed", True)}
            origs = {k: mod.__dict__.get(k, _SENT) for k in patches}
            try:
                sys.modules["hermes_cli.gui_uninstall"] = fake_gui
                for _k, _v in patches.items():
                    mod.__dict__[_k] = _v
                mod._perform_uninstall(project_root=proot, hermes_home=home, full_uninstall=False, remove_profiles=False, named_profiles=[])
                return "%s:%s:%s:%s" % (flags["gw"], str(proot) in flags["rmtree"], flags["home_removed"], proot.exists())
            finally:
                for _k, _v in origs.items():
                    if _v is _SENT:
                        mod.__dict__.pop(_k, None)
                    else:
                        mod.__dict__[_k] = _v
                if saved_gui is None:
                    sys.modules.pop("hermes_cli.gui_uninstall", None)
                else:
                    sys.modules["hermes_cli.gui_uninstall"] = saved_gui
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
