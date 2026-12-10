'''twin for batch349:_set_anti_thrash_recovery_deadline.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_set_anti_thrash_recovery_deadline'
    C_FN = 'cc349_set_deadline_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _calls = []
        class _Self(mod.ContextCompressor):
            def _durable_write(self, op, label, value):
                _calls.append(op)
        _self = _Self.__new__(_Self)
        _self._anti_thrash_recovery_deadline = float(fx.get('current') or 0)
        _self._set_anti_thrash_recovery_deadline(float(fx.get('deadline') or 0))
        return f"{_self._anti_thrash_recovery_deadline}|{bool(_calls)}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
