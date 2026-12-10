'''twin for batch159:compression_skipped_due_to_lock.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = 'compression_skipped_due_to_lock'
    C_FN = 'cc159_skipped_due_lock_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _agent = _types.SimpleNamespace(_compression_skipped_due_to_lock=fx.get('sig'))
        return str(mod.compression_skipped_due_to_lock(_agent))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
