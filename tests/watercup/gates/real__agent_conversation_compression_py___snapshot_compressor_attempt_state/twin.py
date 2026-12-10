'''twin for batch159:_snapshot_compressor_attempt_state.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_snapshot_compressor_attempt_state'
    C_FN = 'cc159_snapshot_state_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        import json as _j
        if fx.get('vars_ok'):
            _comp = _types.SimpleNamespace(**_copy.deepcopy(fx.get('values') or {}))
        else:
            class _Slotted:
                __slots__ = ()
            _comp = _Slotted()
        _r = mod._snapshot_compressor_attempt_state(_comp)
        return _j.dumps(_r, sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
