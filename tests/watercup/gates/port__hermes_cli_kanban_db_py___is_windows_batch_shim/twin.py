'''twin for batch83:_is_windows_batch_shim.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db_dispatch.py'
    PY_FN = '_is_windows_batch_shim'
    C_FN = 'kd83_batch_shim_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        return str(self._mod._is_windows_batch_shim(fx.get('path') or ''))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
