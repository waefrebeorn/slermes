'''twin for hermes_cli/kanban_db.py:_claimer_id.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db.py"
    PY_FN = "_claimer_id"
    C_FN = "kb29_claimer_id_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import socket as _sock, os as _os
        mod = _sys.modules.get("hermes_cli.kanban_db")
        _orig_h = _sock.gethostname
        _orig_p = _os.getpid
        if fx.get("raises"):
            def _boom():
                raise RuntimeError("no host")
            _sock.gethostname = _boom
        else:
            _sock.gethostname = lambda: fx.get("hostname")
        _os.getpid = lambda: fx.get("pid") or 0
        try:
            return mod._claimer_id()
        finally:
            _sock.gethostname = _orig_h
            _os.getpid = _orig_p

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
