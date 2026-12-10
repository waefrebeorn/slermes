'''twin for batch204:_disk_cache_age_seconds.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/models_dev.py'
    PY_FN = '_disk_cache_age_seconds'
    C_FN = 'cc204_disk_age_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl, tempfile, types as _types, os as _os, time as _time
        _root = _pl.Path(tempfile.mkdtemp())
        _cache = _root / 'models_dev_cache.json'
        _o1 = mod._get_cache_path
        _o2 = _time.time
        if fx.get('stat_raises'):
            class _BadPath:
                def exists(self):
                    return True
                def stat(self):
                    raise OSError('nope')
            mod._get_cache_path = lambda: _BadPath()
        else:
            _cache.write_text('{}', encoding='utf-8')
            _mt = float(fx.get('mtime') or 0)
            _os.utime(_cache, (_mt, _mt))
            mod._get_cache_path = lambda: _cache
        _time.time = lambda: float(fx.get('now') or 0)
        try:
            _r = mod._disk_cache_age_seconds()
            return 'None' if _r is None else repr(_r)
        finally:
            mod._get_cache_path = _o1
            _time.time = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
