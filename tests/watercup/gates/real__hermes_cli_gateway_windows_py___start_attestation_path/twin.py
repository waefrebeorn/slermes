'''twin for batch428:_start_attestation_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway_windows.py'
    PY_FN = '_start_attestation_path'
    C_FN = 'cc428_attestation_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl
        _o1 = getattr(mod, '_hermes_home', None)
        if _o1 is not None:
            mod._hermes_home = lambda: _pl.Path(fx.get('default_home') or '')
        _o2 = getattr(mod, '_START_ATTESTATION_RELATIVE', None)
        if _o2 is not None:
            mod._START_ATTESTATION_RELATIVE = tuple(fx.get('rel') or ())
        try:
            _h = _pl.Path(fx.get('home')) if fx.get('home') else None
            return str(mod._start_attestation_path(_h))
        finally:
            if _o1 is not None:
                mod._hermes_home = _o1
            if _o2 is not None:
                mod._START_ATTESTATION_RELATIVE = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
