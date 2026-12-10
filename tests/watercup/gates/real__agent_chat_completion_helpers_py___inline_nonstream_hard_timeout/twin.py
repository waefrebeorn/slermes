'''twin for batch134:_inline_nonstream_hard_timeout.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/chat_completion_helpers.py'
    PY_FN = '_inline_nonstream_hard_timeout'
    C_FN = 'cc134_inline_hard_timeout_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys
        _had = 'httpx' in _sys.modules
        _prev = _sys.modules.get('httpx')
        if not fx.get('httpx_available'):
            _sys.modules['httpx'] = None
        try:
            _r = mod._inline_nonstream_hard_timeout(fx.get('stale') or 0.0)
            return repr(_r)
        finally:
            if _had:
                _sys.modules['httpx'] = _prev
            else:
                _sys.modules.pop('httpx', None)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
