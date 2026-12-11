'''twin for batch436:_marker_is_stale.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/status.py'
    PY_FN = '_marker_is_stale'
    C_FN = 'cc436_marker_is_stale_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import datetime as _dt
        _o1 = getattr(mod, 'datetime', None)
        class _FakeDT(_dt.datetime):
            @classmethod
            def now(cls, tz=None):
                return cls(2026, 1, 1, 0, 0, 0, tzinfo=tz)
            @classmethod
            def fromisoformat(cls, s):
                if fx.get('raises'):
                    raise ValueError('x')
                return cls(2026, 1, 1, 0, 0, 0, tzinfo=_dt.timezone.utc) - _dt.timedelta(seconds=float(fx.get('age_s') or 0))
        mod.datetime = _FakeDT
        try:
            return str(mod._marker_is_stale('2026-01-01T00:00:00+00:00', int(fx.get('ttl_s') or 0)))
        finally:
            if _o1 is not None:
                mod.datetime = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
