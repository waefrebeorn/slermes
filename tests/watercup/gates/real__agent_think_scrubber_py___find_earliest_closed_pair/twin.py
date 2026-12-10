'''twin for batch89:_find_earliest_closed_pair.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/think_scrubber.py'
    PY_FN = '_find_earliest_closed_pair'
    C_FN = 'ts89_earliest_pair_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        _obj = self._mod.StreamingThinkScrubber()
        _r = _obj._find_earliest_closed_pair(fx.get('buf') or '')
        return f"{_r[0]},{_r[1]}" if _r else "None"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
