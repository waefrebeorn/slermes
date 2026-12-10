'''twin for hermes_cli/kanban_db_connect.py:_validate_sqlite_header.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db_connect.py"
    PY_FN = "_validate_sqlite_header"
    C_FN = "kbc30_validate_sqlite_header_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        from pathlib import Path as _P
        import tempfile as _tf, os as _os
        mod = _sys.modules.get("hermes_cli.kanban_db_connect")
        if fx.get("kind") == "missing":
            _path = _P(fx.get("path") or "") / "definitely-missing.db"
            try:
                mod._validate_sqlite_header(_path)
                return "ok"
            except Exception as e:
                return "exc:%s:%s" % (type(e).__name__, e)
        _fd, _name = _tf.mkstemp(suffix=".db")
        try:
            if fx.get("kind") == "content":
                _os.write(_fd, bytes.fromhex(fx.get("head_hex") or ""))
            _os.close(_fd)
            _fd = -1
            try:
                mod._validate_sqlite_header(_P(_name))
                return "ok"
            except Exception as e:
                return "exc:%s:%s" % (type(e).__name__, str(e).replace(_name, fx.get("path") or "DBPATH"))
        finally:
            if _fd >= 0:
                _os.close(_fd)
            _os.unlink(_name)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
