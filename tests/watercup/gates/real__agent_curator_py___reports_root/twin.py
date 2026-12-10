'''twin for batch218:_reports_root.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/curator.py'
    PY_FN = '_reports_root'
    C_FN = 'cc218_reports_root_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl
        import hermes_constants as _hc
        _o1 = getattr(mod, 'get_hermes_home', None)
        _o2 = _hc.get_hermes_home
        mod.get_hermes_home = lambda: _pl.Path(fx.get('home') or '')
        _hc.get_hermes_home = lambda: _pl.Path(fx.get('home') or '')
        try:
            return str(mod._reports_root())
        finally:
            if _o1 is not None:
                mod.get_hermes_home = _o1
            _hc.get_hermes_home = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
