'''twin for batch95:_escape_invalid_chars_in_json_strings.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/message_sanitization.py'
    PY_FN = '_escape_invalid_chars_in_json_strings'
    C_FN = 'ms95_escape_invalid_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        from agent.message_sanitization import _escape_invalid_chars_in_json_strings as _f
        return _f(fx.get('raw') or '')

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
