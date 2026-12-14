'''twin for batch83:_worker_survived_termination.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db_dispatch.py'
    PY_FN = '_worker_survived_termination'
    C_FN = 'kd83_worker_survived_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import copy as _copy
        return str(self._mod._worker_survived_termination(_copy.deepcopy(fx.get('termination'))))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
