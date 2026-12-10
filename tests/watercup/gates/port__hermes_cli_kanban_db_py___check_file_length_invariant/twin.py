'''twin for hermes_cli/kanban_db_connect.py:_check_file_length_invariant.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db_connect.py"
    PY_FN = "_check_file_length_invariant"
    C_FN = "kbc29_check_file_length_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import sqlite3 as _sq
        import hermes_cli.sqlite_safe_read as _ssr
        mod = _sys.modules.get("hermes_cli.kanban_db_connect")
        class _Cur:
            def __init__(self, row):
                self._row = row
            def fetchone(self):
                return self._row
        class _Conn:
            def execute(self, sql):
                if fx.get("pragma_raises"):
                    raise _sq.OperationalError("pragma boom")
                _jm = fx.get("journal_mode")
                return _Cur((_jm,) if _jm is not None else None)
        _orig = getattr(_ssr, "file_length_matches_header", None)
        if _orig is not None:
            _mv = fx.get("matches")
            _ssr.file_length_matches_header = lambda conn: _mv
        try:
            mod._check_file_length_invariant(_Conn())
            return "ok"
        except Exception as e:
            return "exc:%s:%s" % (type(e).__name__, e)
        finally:
            if _orig is not None:
                _ssr.file_length_matches_header = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
