'''twin for batch181:_reset_aux_semaphores.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/auxiliary_client.py'
    PY_FN = '_reset_aux_semaphores'
    C_FN = 'cc181_reset_semaphores_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = mod._aux_sync_semaphores
        _o2 = mod._aux_async_semaphores
        mod._aux_sync_semaphores = {f'k{i}': object() for i in range(fx.get('sync_before') or 0)}
        mod._aux_async_semaphores = {f'k{i}': object() for i in range(fx.get('async_before') or 0)}
        try:
            mod._reset_aux_semaphores()
            return f"{len(mod._aux_sync_semaphores)}|{len(mod._aux_async_semaphores)}"
        finally:
            mod._aux_sync_semaphores = _o1
            mod._aux_async_semaphores = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
