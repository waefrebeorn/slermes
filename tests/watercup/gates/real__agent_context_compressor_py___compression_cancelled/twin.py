'''twin for batch356:_compression_cancelled.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_compression_cancelled'
    C_FN = 'cc356_compression_cancelled_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        class _Self(mod.ContextCompressor):
            pass
        _self = _Self.__new__(_Self)
        if fx.get('has_check'):
            def _check():
                if fx.get('check_raises'):
                    raise RuntimeError('x')
                return bool(fx.get('check_result'))
            _self._compression_cancelled_check = _check
        else:
            _self._compression_cancelled_check = None
        return str(_self._compression_cancelled())

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
