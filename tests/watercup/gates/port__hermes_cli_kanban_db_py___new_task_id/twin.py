'''twin for batch258:_new_task_id.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db.py'
    PY_FN = '_new_task_id'
    C_FN = 'cc258_new_task_id_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import secrets as _secrets
        _o1 = _secrets.token_hex
        _secrets.token_hex = lambda n=4: fx.get('hex') or ''
        try:
            return mod._new_task_id()
        finally:
            _secrets.token_hex = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
