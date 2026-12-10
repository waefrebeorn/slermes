'''twin for batch320:_nous_recommended_disk_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/models.py'
    PY_FN = '_nous_recommended_disk_path'
    C_FN = 'cc320_nous_disk_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_constants as _hc, pathlib as _pl
        _o1 = getattr(_hc, 'get_hermes_home', None)
        if _o1 is not None:
            _hc.get_hermes_home = lambda: _pl.Path(fx.get('home') or '')
        try:
            return str(mod._nous_recommended_disk_path())
        finally:
            if _o1 is not None:
                _hc.get_hermes_home = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
