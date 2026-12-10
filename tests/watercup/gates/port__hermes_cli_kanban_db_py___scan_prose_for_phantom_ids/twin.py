'''twin for batch258:_scan_prose_for_phantom_ids.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db.py'
    PY_FN = '_scan_prose_for_phantom_ids'
    C_FN = 'cc258_scan_phantom_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        class _Conn:
            def execute(self, sql, params):
                _present = set(fx.get('present_ids') or [])
                class _Cur:
                    def fetchall(self):
                        return [{'id': p} for p in params if p in _present]
                return _Cur()
        return _j.dumps(mod._scan_prose_for_phantom_ids(_Conn(), fx.get('text') or ''), sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
