'''twin for batch185:_scan_context_content.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/prompt_builder.py'
    PY_FN = '_scan_context_content'
    C_FN = 'cc185_scan_context_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = mod._scan_for_threats
        mod._scan_for_threats = lambda content, scope='context': list(fx.get('findings') or [])
        try:
            return mod._scan_context_content(fx.get('content') or '', fx.get('filename') or '',
                                             user_authored=bool(fx.get('user_authored')))
        finally:
            mod._scan_for_threats = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
