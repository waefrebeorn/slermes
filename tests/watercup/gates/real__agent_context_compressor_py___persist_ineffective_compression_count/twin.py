'''twin for batch411:_persist_ineffective_compression_count.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_persist_ineffective_compression_count'
    C_FN = 'cc411_persist_ineffective_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _captured = {}
        class _Sub(mod.ContextCompressor):
            def _durable_write(self, op, label, value):
                _captured['call'] = [op, label, value]
        _self = _Sub.__new__(_Sub)
        _self._ineffective_compression_count = int(fx.get('count') or 0)
        _self._persist_ineffective_compression_count()
        return _j.dumps([_captured.get('call')], sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
