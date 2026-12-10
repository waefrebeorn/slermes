'''twin for batch72:_is_busy_error.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db_connect.py'
    PY_FN = '_is_busy_error'
    C_FN = 'kb72_is_busy_error_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import sqlite3 as _sq
        _exc = _sq.OperationalError(fx.get('message') or '') if fx.get('is_operational') else RuntimeError(fx.get('message') or '')
        return self._mod._is_busy_error(_exc)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
