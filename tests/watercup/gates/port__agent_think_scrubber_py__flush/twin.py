'''twin for batch89:StreamingThinkScrubber.flush.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/think_scrubber.py'
    PY_FN = 'StreamingThinkScrubber.flush'
    C_FN = 'ts89_flush_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        _obj = self._mod.StreamingThinkScrubber()
        for _c in (fx.get('chunks') or []):
            _obj.feed(_c or '')
        return _obj.flush()

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
