'''twin for batch150:_ra.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_ra'
    C_FN = 'cc150_ra_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys
        import types as _types
        _fake = _types.ModuleType('run_agent')
        _fake.marker = fx.get('marker')
        _prev = _sys.modules.get('run_agent')
        _sys.modules['run_agent'] = _fake
        try:
            _r = mod._ra()
            return str(_r.marker)
        finally:
            if _prev is not None:
                _sys.modules['run_agent'] = _prev
            else:
                _sys.modules.pop('run_agent', None)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
