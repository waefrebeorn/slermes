'''twin for batch261:RelayAdapter._dm_top_level_threads_as_sessions.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'RelayAdapter._dm_top_level_threads_as_sessions'
    C_FN = 'cc261_dm_threads_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy
        _Sub = type('Sub', (mod.RelayAdapter,), {})
        _obj = _Sub.__new__(_Sub)
        _obj.config = _types.SimpleNamespace(extra=_copy.deepcopy(fx.get('extra')))
        return str(_obj._dm_top_level_threads_as_sessions())

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
