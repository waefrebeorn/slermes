'''twin for batch110:_emit_inline_diff.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/display.py'
    PY_FN = '_emit_inline_diff'
    C_FN = 'cc110_emit_inline_diff_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _ot = mod.t
        mod.t = lambda key, **kw: 'HEADER'
        _printed = []
        def _pf(line):
            if fx.get('print_raises') and len(_printed) >= 1:
                raise RuntimeError('boom')
            _printed.append(line)
        try:
            _r = mod._emit_inline_diff(fx.get('diff_text'), None if fx.get('print_none') else _pf)
            return f"{_r}|" + chr(31).join(_printed)
        finally:
            mod.t = _ot

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
