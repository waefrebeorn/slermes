'''twin for batch152:_record_codex_compaction_failure.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression_codex.py'
    PY_FN = '_record_codex_compaction_failure'
    C_FN = 'cc152_record_codex_failure_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _cap = []
        def _rec(seconds, error):
            _cap.append((seconds, error))
            if fx.get('recorder_raises'):
                raise RuntimeError('boom')
        if fx.get('has_recorder'):
            _comp = _types.SimpleNamespace(_record_compression_failure_cooldown=_rec)
        else:
            _comp = _types.SimpleNamespace()
        _agent = _types.SimpleNamespace(context_compressor=_comp)
        mod._record_codex_compaction_failure(_agent, fx.get('error') or '')
        if _cap:
            return f"True|{_cap[0][0]}|{_cap[0][1]}"
        return f"False|600|{fx.get('error') or ''}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
