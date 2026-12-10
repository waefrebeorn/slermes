'''twin for tools/code_execution_tool.py:_resolve_child_cwd.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/code_execution_tool.py"
    PY_FN = "_resolve_child_cwd"
    C_FN = "cet41_resolve_child_cwd_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import os as _os
        import tools.terminal_tool as _tt
        import tools.file_tools_paths as _ftp
        import agent.runtime_cwd as _rc
        mod = _sys.modules.get("tools.code_execution_tool")
        _o1 = getattr(_tt, "get_session_cwd", None)
        _o2 = getattr(_ftp, "_registered_task_cwd_override", None)
        _o3 = getattr(_rc, "scope_terminal_cwd", None)
        _o4 = _os.getcwd
        _o5 = _os.path.isdir
        if _o1 is not None: _tt.get_session_cwd = lambda tid: fx.get("recorded")
        if _o2 is not None: _ftp._registered_task_cwd_override = lambda tid: fx.get("session_cwd")
        if _o3 is not None: _rc.scope_terminal_cwd = lambda: fx.get("scope_cwd") or ""
        _os.getcwd = lambda: fx.get("getcwd") or ""
        _dirs = set()
        if fx.get("recorded_isdir"): _dirs.add(fx.get("recorded"))
        if fx.get("session_isdir"): _dirs.add(fx.get("session_cwd"))
        if fx.get("scope_isdir"):
            _sc = (fx.get("scope_cwd") or "").strip()
            if _sc.startswith("~"):
                _sc = (fx.get("home") or "") + _sc[1:]
            _dirs.add(_sc)
        if fx.get("getcwd_isdir"): _dirs.add(fx.get("getcwd"))
        _os.path.isdir = lambda p: p in _dirs
        _oeu = _os.path.expanduser
        _home = fx.get("home") or ""
        _os.path.expanduser = lambda p: (_home + p[1:]) if isinstance(p, str) and p.startswith("~") else p
        try:
            return mod._resolve_child_cwd(fx.get("mode") or "", fx.get("staging_dir") or "", fx.get("task_id") or "")
        finally:
            if _o1 is not None: _tt.get_session_cwd = _o1
            if _o2 is not None: _ftp._registered_task_cwd_override = _o2
            if _o3 is not None: _rc.scope_terminal_cwd = _o3
            _os.getcwd = _o4
            _os.path.isdir = _o5
            _os.path.expanduser = _oeu

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
