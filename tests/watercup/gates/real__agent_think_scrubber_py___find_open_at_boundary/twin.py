'''twin for batch89:_find_open_at_boundary.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/think_scrubber.py'
    PY_FN = '_find_open_at_boundary'
    C_FN = 'ts89_open_boundary_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        _obj = self._mod.StreamingThinkScrubber()
        _obj._last_emitted_ended_newline = bool(fx.get('last_newline'))
        _emitted = [fx.get('emitted_last')] if isinstance(fx.get('emitted_last'), str) else []
        _r = _obj._find_open_at_boundary(fx.get('buf') or '', _emitted)
        return f"{_r[0]},{_r[1]}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
