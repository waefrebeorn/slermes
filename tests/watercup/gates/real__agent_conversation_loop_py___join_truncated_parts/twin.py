'''twin for batch139:_join_truncated_parts.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_join_truncated_parts'
    C_FN = 'cc139_join_truncated_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = mod._continuation_overlap_length
        mod._continuation_overlap_length = lambda a, b: fx.get('overlap') or 0
        try:
            _parts = [(p[0], p[1]) for p in (fx.get('parts') or [])]
            return mod._join_truncated_parts(_parts)
        finally:
            mod._continuation_overlap_length = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
