'''twin for batch89:StreamingThinkScrubber.__init__.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/think_scrubber.py'
    PY_FN = 'StreamingThinkScrubber.__init__'
    C_FN = 'ts89_init_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        _obj = self._mod.StreamingThinkScrubber()
        return f"{_obj._in_block}|{_obj._buf}|{_obj._last_emitted_ended_newline}|{_obj.last_hidden}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
