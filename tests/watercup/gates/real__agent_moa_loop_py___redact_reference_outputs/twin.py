'''twin for batch118:_redact_reference_outputs.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/moa_loop.py'
    PY_FN = '_redact_reference_outputs'
    C_FN = 'cc118_redact_reference_outputs_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _o1 = mod._redact_reference_text
        mod._redact_reference_text = lambda t: f'R<{t}>' if isinstance(t, str) else t
        try:
            _outs = [(o[0], o[1], o[2]) for o in (fx.get('outputs') or [])]
            return _j.dumps(mod._redact_reference_outputs(_outs), sort_keys=True)
        finally:
            mod._redact_reference_text = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
