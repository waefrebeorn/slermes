'''twin for batch378:_is_fd_exhaustion_text.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'cron/scheduler.py'
    PY_FN = '_is_fd_exhaustion_text'
    C_FN = 'cc378_fd_text_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        return str(mod._is_fd_exhaustion_text(fx.get('text') or ''))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
