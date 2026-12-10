'''twin for batch311:_strict_path_exists.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/status.py'
    PY_FN = '_strict_path_exists'
    C_FN = 'cc311_strict_exists_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl, json as _j
        _root = _pl.Path('C:/Users/eman5/AppData/Local/hermes/cache/scratch/status311')
        _root.mkdir(parents=True, exist_ok=True)
        _p = _root / 'probe.txt'
        if fx.get('exists'):
            _p.touch()
        else:
            _p.unlink(missing_ok=True)
        _o1 = getattr(_pl.Path, 'stat', None)
        _calls = []
        def _stat(self, *a, **kw):
            _calls.append(['stat'])
            return _o1(self, *a, **kw)
        if _o1 is not None:
            _pl.Path.stat = _stat
        try:
            _r = mod._strict_path_exists(_p, 'probe')
            return f"{_r}|{_j.dumps(_calls)}"
        finally:
            if _o1 is not None:
                _pl.Path.stat = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
