'''twin for batch378:_utcnow_iso_ms.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'cron/scheduler.py'
    PY_FN = '_utcnow_iso_ms'
    C_FN = 'cc378_utcnow_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from datetime import timezone as _tz
        class _FakeDT:
            @staticmethod
            def now(tz=None):
                import datetime as _dmod
                return _dmod.datetime(2026, 12, 10, 18, 0, 0, 123000, tzinfo=_tz.utc)
        _o1 = getattr(mod, 'datetime', None)
        if _o1 is not None:
            mod.datetime = _FakeDT
        try:
            return mod._utcnow_iso_ms()
        finally:
            if _o1 is not None:
                mod.datetime = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
