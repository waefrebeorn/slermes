'''twin for batch118:_redact_reference_text.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/moa_loop.py'
    PY_FN = '_redact_reference_text'
    C_FN = 'cc118_redact_reference_text_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import agent.redact as _red
        _o1 = _red.redact_sensitive_text
        _red.redact_sensitive_text = lambda t, force=False, code_file=False: f'S<{t}>'
        try:
            return self._mod._redact_reference_text(fx.get('text'))
        finally:
            _red.redact_sensitive_text = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
