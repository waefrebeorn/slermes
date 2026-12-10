'''twin for batch89:reset.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/think_scrubber.py'
    PY_FN = 'reset'
    C_FN = 'ts89_reset_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _obj = mod.StreamingThinkScrubber()
        for _c in (fx.get('before') or []):
            _obj.feed(_c or '')
        _obj.reset()
        _outs = [_obj.feed(_c or '') for _c in (fx.get('after') or [])]
        _outs.append(_obj.flush())
        return f"{_j.dumps(_outs)}|{_obj.last_hidden}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
