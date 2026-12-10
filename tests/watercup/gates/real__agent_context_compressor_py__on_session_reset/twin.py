'''twin for batch354:on_session_reset.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = 'on_session_reset'
    C_FN = 'cc354_session_reset_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _calls = []
        class _Self(mod.ContextCompressor):
            def _reset_session_compaction_state(self):
                _calls.append(['reset_session_compaction_state'])
            def _reset_micro_compact_cursor_state(self):
                _calls.append(['reset_micro_compact_cursor_state'])
        _self = _Self.__new__(_Self)
        _base = mod.ContextCompressor.__bases__[0] if mod.ContextCompressor.__bases__ else None
        _orig_super = getattr(_base, 'on_session_reset', None) if _base is not None else None
        if _base is not None and _orig_super is not None:
            def _super_reset(self):
                _calls.append(['super_on_session_reset'])
            _base.on_session_reset = _super_reset
        try:
            _self._micro_compact_passes = 1
            _self.on_session_reset()
            _all = [['super_on_session_reset']] + _calls
            return _j.dumps(_all)
        finally:
            if _base is not None and _orig_super is not None:
                _base.on_session_reset = _orig_super

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
