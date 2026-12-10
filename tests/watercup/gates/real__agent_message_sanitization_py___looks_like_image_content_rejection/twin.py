'''twin for batch95:_looks_like_image_content_rejection.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/message_sanitization.py'
    PY_FN = '_looks_like_image_content_rejection'
    C_FN = 'ms95_looks_image_rejection_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        from agent.message_sanitization import _looks_like_image_content_rejection as _f
        return str(_f(fx.get('error_body')))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
