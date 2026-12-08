"""source_exec twin (never imports hermes_cli/update_cmd.py)."""
import ast
import contextlib
import importlib
import io
import json
import logging as _logging
import os
import re
import shlex
import subprocess
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

def _load_fn():
        import ast as _ast
        from watercup_paths import quarry_root as _qr
        _src = (_qr() / 'hermes_cli/update_cmd_windows.py').read_text(encoding="utf-8")
        _tree = _ast.parse(_src)
        _defs = {}
        _assigns = []
        for _n in _tree.body:
            if isinstance(_n, (_ast.FunctionDef, _ast.AsyncFunctionDef)):
                _defs[_n.name] = _n
            elif isinstance(_n, _ast.Assign):
                _assigns.append(_n)
            elif isinstance(_n, _ast.AnnAssign) and isinstance(_n.target, _ast.Name):
                _assigns.append(_n)
        _want_defs = set()
        _want_names = set()
        _stack = ['_refresh_bootstrap_cache_scripts']
        while _stack:
            _nm = _stack.pop()
            if _nm in _want_defs or _nm not in _defs:
                continue
            _want_defs.add(_nm)
            for _x in _ast.walk(_defs[_nm]):
                if isinstance(_x, _ast.Name):
                    _want_names.add(_x.id)
                    if _x.id in _defs:
                        _stack.append(_x.id)
        for _a in _assigns:
            _tnames = [_t.id for _t in (_a.targets if isinstance(_a, _ast.Assign) else [_a.target]) if isinstance(_t, _ast.Name)]
            if any(_tn in _want_names for _tn in _tnames):
                for _x in _ast.walk(_a):
                    if isinstance(_x, _ast.Name):
                        _want_names.add(_x.id)
                        if _x.id in _defs and _x.id not in _want_defs:
                            _stack.append(_x.id)
        while _stack:
            _nm = _stack.pop()
            if _nm in _want_defs or _nm not in _defs:
                continue
            _want_defs.add(_nm)
            for _x in _ast.walk(_defs[_nm]):
                if isinstance(_x, _ast.Name):
                    _want_names.add(_x.id)
                    if _x.id in _defs:
                        _stack.append(_x.id)
        _ns = {"__name__": "source_exec", "os": os, "re": re, "shlex": shlex, "subprocess": subprocess, "json": json, "sys": sys, "Path": Path, "suppress": contextlib.suppress, "logger": _logging.getLogger("source_exec"), "datetime": datetime, "UTC": timezone.utc, "timedelta": timedelta}
        try:
            _ns["stop_historical_updater"] = __import__("hermes_cli._old_updater", fromlist=["stop_historical_updater"]).stop_historical_updater
        except Exception:
            pass
        _mod_code = _ast.Module(body=[_a for _a in _assigns if any(isinstance(_x, _ast.Name) and _x.id in _want_names for _x in _ast.walk(_a))], type_ignores=[])
        try:
            exec(compile(_mod_code, 'hermes_cli/update_cmd_windows.py', "exec"), _ns)
        except Exception:
            for _a in _mod_code.body:
                try:
                    exec(compile(_ast.Module(body=[_a], type_ignores=[]), 'hermes_cli/update_cmd_windows.py', "exec"), _ns)
                except Exception:
                    pass
        _def_code = _ast.Module(body=[_defs[_nm] for _nm in _defs if _nm in _want_defs], type_ignores=[])
        exec(compile(_def_code, 'hermes_cli/update_cmd_windows.py', "exec"), _ns)
        return _ns['_refresh_bootstrap_cache_scripts']

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_cmd.py"
    PY_FN = "_refresh_bootstrap_cache_scripts"
    C_FN = "_refresh_bootstrap_cache_scripts"

    def __init__(self):
        self._mod = types.SimpleNamespace()
        self._fn = _load_fn()
        self.last_case_errors = []
        self.last_value_type = None

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        home = Path(tempfile.mkdtemp(prefix="ve-boot-"))
        stub = types.ModuleType("hermes_cli.update_cmd")
        stub._m = lambda: types.SimpleNamespace(get_hermes_home=lambda: home)
        sys.modules["hermes_cli.update_cmd"] = stub
        self._fn.__globals__["_best_effort"] = importlib.import_module("hermes_cli.update_cmd_common")._best_effort
        r = self._fn("main")
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
