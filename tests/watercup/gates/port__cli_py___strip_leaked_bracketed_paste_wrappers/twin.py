'''twin for batch426:_strip_leaked_bracketed_paste_wrappers.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'cli.py'
    PY_FN = '_strip_leaked_bracketed_paste_wrappers'
    C_FN = 'cc426_strip_paste_wrappers_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_strip_leaked_bracketed_paste_wrappers', None)
        try:
            return mod._strip_leaked_bracketed_paste_wrappers(fx.get('text') or '')
        finally:
            pass

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
