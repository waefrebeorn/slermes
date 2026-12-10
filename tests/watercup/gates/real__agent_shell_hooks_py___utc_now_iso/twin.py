'''twin for batch210:_utc_now_iso.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/shell_hooks.py'
    PY_FN = '_utc_now_iso'
    C_FN = 'cc210_utc_now_iso_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _o1 = mod.datetime
        class _DT:
            @staticmethod
            def now(tz=None):
                return _types.SimpleNamespace(isoformat=lambda: fx.get('iso') or '')
        mod.datetime = _DT
        try:
            return mod._utc_now_iso()
        finally:
            mod.datetime = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
