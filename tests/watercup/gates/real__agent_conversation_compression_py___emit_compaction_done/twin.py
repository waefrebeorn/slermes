'''twin for batch157:_emit_compaction_done.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_emit_compaction_done'
    C_FN = 'cc157_emit_done_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _cap = []
        def _cb(kind, msg):
            _cap.append((kind, msg))
            if fx.get('callback_raises'):
                raise RuntimeError('boom')
        _agent = _types.SimpleNamespace(status_callback=_cb if fx.get('has_callback') else None)
        mod._emit_compaction_done(_agent)
        if _cap:
            return f"True|{_cap[0][0]}|{_cap[0][1]}"
        return "False|"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
