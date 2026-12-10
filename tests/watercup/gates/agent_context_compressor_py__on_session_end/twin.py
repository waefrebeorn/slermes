'''twin for batch354:on_session_end.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = 'on_session_end'
    C_FN = 'cc354_session_end_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _calls = []
        class _Self(mod.ContextCompressor):
            def _reset_session_compaction_state(self):
                _calls.append(['reset_session_compaction_state'])
        _self = _Self.__new__(_Self)
        _self.on_session_end(fx.get('session_id') or '', [])
        return _j.dumps(_calls)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
