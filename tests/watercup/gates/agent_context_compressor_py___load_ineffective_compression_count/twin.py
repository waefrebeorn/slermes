'''twin for batch350:_load_ineffective_compression_count.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_load_ineffective_compression_count'
    C_FN = 'cc350_load_ineffective_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        class _Self(mod.ContextCompressor):
            def _load_durable(self, attr, op, label, conv, default, *a, **kw):
                setattr(self, attr, conv(fx.get('stored')) if fx.get('stored') is not None else default)
        _self = _Self.__new__(_Self)
        _self._load_ineffective_compression_count()
        return str(_self._ineffective_compression_count)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
