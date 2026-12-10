'''twin for batch334:_compression_block_reason.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_compression_block_reason'
    C_FN = 'cc334_block_reason_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _o1 = getattr(mod, 'time', None)
        if _o1 is not None:
            mod.time = _types.SimpleNamespace(monotonic=lambda: float(fx.get('now_mono') or 0))
        class _Self(mod.ContextCompressor):
            pass
        _self = _Self.__new__(_Self)
        _self._summary_failure_cooldown_until = float(fx.get('cooldown_until') or 0)
        _self._structural_no_op_backoff_until = float(fx.get('structural_until') or 0)
        _self._ineffective_compression_count = int(fx.get('ineffective_count') or 0)
        try:
            _r = _self._compression_block_reason(ignore_cooldown=bool(fx.get('ignore_cooldown')))
            return str(_r) if _r is not None else 'None'
        finally:
            if _o1 is not None:
                mod.time = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
