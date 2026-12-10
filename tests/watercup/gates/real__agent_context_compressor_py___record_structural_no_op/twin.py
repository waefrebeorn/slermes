'''twin for batch352:_record_structural_no_op.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_record_structural_no_op'
    C_FN = 'cc352_record_structural_json'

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
        _self._structural_no_op_backoff_until = 0.0
        _self._structural_no_op_len = 0
        _self._STRUCTURAL_NO_OP_BACKOFF_SECONDS = float(fx.get('backoff_secs') or 0)
        _self.quiet_mode = True
        try:
            _self._record_structural_no_op(fx.get('reason') or '', int(fx.get('n_messages') or 0))
            return f"{_self._structural_no_op_backoff_until}|{_self._structural_no_op_len}"
        finally:
            if _o1 is not None:
                mod.time = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
