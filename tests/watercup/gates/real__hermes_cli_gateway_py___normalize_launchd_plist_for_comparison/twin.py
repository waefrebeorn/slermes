'''twin for batch364:_normalize_launchd_plist_for_comparison.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway.py'
    PY_FN = '_normalize_launchd_plist_for_comparison'
    C_FN = 'cc364_normalize_plist_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli.gateway_launchd as _gl
        _o1 = getattr(_gl, 'normalize_plist_path_for_comparison', None)
        if _o1 is not None:
            _gl.normalize_plist_path_for_comparison = lambda text: fx.get('normalized') or ''
        try:
            return mod._normalize_launchd_plist_for_comparison(fx.get('text') or '')
        finally:
            if _o1 is not None:
                _gl.normalize_plist_path_for_comparison = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
