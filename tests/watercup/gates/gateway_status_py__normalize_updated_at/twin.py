'''twin for batch379:normalize_updated_at.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/status.py'
    PY_FN = 'normalize_updated_at'
    C_FN = 'cc379_normalize_updated_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _real_dt = mod.datetime
        _UTC = mod.UTC
        class _FakeDT(_real_dt):
            @classmethod
            def fromisoformat(cls, raw):
                if not fx.get('parse_ok'):
                    raise ValueError('bad iso')
                return _real_dt.fromisoformat(fx.get('parsed_iso') or raw)
            @classmethod
            def now(cls, tz=None):
                import datetime as _dmod
                return _real_dt.fromtimestamp(float(fx.get('now_ts') or 0), tz=_UTC)
            @classmethod
            def fromtimestamp(cls, seconds, tz=None):
                if fx.get('epoch_raises'):
                    raise OverflowError('x')
                _iso = fx.get('epoch_iso')
                return _FakeVal(_iso) if _iso else _real_dt.fromtimestamp(seconds, tz=tz)
        class _FakeVal:
            def __init__(self, iso):
                self._iso = iso
            def isoformat(self):
                return self._iso
        _o1 = getattr(mod, 'datetime', None)
        _o2 = getattr(mod, '_EPOCH_MIN_PLAUSIBLE', None)
        if _o1 is not None:
            mod.datetime = _FakeDT
        if _o2 is not None:
            mod._EPOCH_MIN_PLAUSIBLE = float(fx.get('epoch_min') or 0)
        try:
            _r = mod.normalize_updated_at(_copy.deepcopy(fx.get('value')))
            return _r if _r is not None else 'None'
        finally:
            if _o1 is not None:
                mod.datetime = _o1
            if _o2 is not None:
                mod._EPOCH_MIN_PLAUSIBLE = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
