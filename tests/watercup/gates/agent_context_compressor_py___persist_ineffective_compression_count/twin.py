'''twin for batch350:_persist_ineffective_compression_count.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_persist_ineffective_compression_count'
    C_FN = 'cc350_persist_ineffective_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _calls = []
        class _Self(mod.ContextCompressor):
            def _durable_write(self, op, label, value):
                _calls.append((op, value))
        _self = _Self.__new__(_Self)
        _self._ineffective_compression_count = int(fx.get('count') or 0)
        _self._persist_ineffective_compression_count()
        return f"{fx.get('count')}|{bool(_calls)}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
