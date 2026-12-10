'''twin for hermes_cli/projects_db.py:_primary_path_key.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/projects_db.py"
    PY_FN = "_primary_path_key"
    C_FN = "pdb36_primary_path_key_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.projects_db")
        import os as _os
        import ntpath as _nt
        _oeu = _os.path.expanduser
        _oab = _os.path.abspath
        _cwd = fx.get("cwd") or ""
        _home = fx.get("home") or ""
        def _eu(p):
            if isinstance(p, str) and p.startswith("~") and (len(p) == 1 or p[1] in "/\\"):
                return _home + p[1:]
            return p
        def _ab(p):
            if _nt.isabs(p):
                return _nt.normpath(p)
            return _nt.normpath(_nt.join(_cwd, p))
        _os.path.expanduser = _eu
        _os.path.abspath = _ab
        try:
            return mod._primary_path_key(fx.get("path") or "")
        finally:
            _os.path.expanduser = _oeu
            _os.path.abspath = _oab
    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
