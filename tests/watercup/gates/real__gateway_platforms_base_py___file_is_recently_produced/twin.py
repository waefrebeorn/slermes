'''twin for batch396:_file_is_recently_produced.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = '_file_is_recently_produced'
    C_FN = 'cc396_file_recent_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, time as _time
        _o1 = getattr(_time, 'time', None)
        _o2 = getattr(mod, 'time', None)
        def _now():
            return float(fx.get('now') or 0)
        if _o2 is not None:
            try:
                _o2.time = _now
            except Exception:
                pass
        _o3 = getattr(_time, 'time', None)
        _time.time = _now
        class _FakePath:
            def stat(self):
                if fx.get('stat_raises'):
                    raise OSError('x')
                return _types.SimpleNamespace(st_mtime=float(fx.get('mtime') or 0))
        try:
            return str(mod._file_is_recently_produced(_FakePath(), float(fx.get('window') or 0)))
        finally:
            _time.time = _o3
            if _o2 is not None:
                try:
                    _o2.time = _o1
                except Exception:
                    pass

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
