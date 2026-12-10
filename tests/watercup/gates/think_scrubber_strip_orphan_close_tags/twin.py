'''twin for batch89:_strip_orphan_close_tags.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/think_scrubber.py'
    PY_FN = '_strip_orphan_close_tags'
    C_FN = 'ts89_strip_orphan_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        return self._mod.StreamingThinkScrubber._strip_orphan_close_tags(fx.get('text') or '')

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
