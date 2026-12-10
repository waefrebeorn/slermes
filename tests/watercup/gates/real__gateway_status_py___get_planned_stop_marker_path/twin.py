'''twin for batch310:_get_planned_stop_marker_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/status.py'
    PY_FN = '_get_planned_stop_marker_path'
    C_FN = 'cc310_planned_stop_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl
        _o1 = getattr(mod, 'get_process_hermes_home', None)
        if _o1 is not None:
            mod.get_process_hermes_home = lambda: _pl.Path(fx.get('home') or '')
        try:
            return str(mod._get_planned_stop_marker_path())
        finally:
            if _o1 is not None:
                mod.get_process_hermes_home = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
