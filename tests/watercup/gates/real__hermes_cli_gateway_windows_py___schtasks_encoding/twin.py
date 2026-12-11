'''twin for batch391:_schtasks_encoding.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway_windows.py'
    PY_FN = '_schtasks_encoding'
    C_FN = 'cc391_schtasks_encoding_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import locale as _locale
        _o1 = getattr(_locale, 'getpreferredencoding', None)
        if _o1 is not None:
            def _gp(do_setlocale=True):
                if fx.get('raises'):
                    raise RuntimeError('x')
                return fx.get('preferred')
            _locale.getpreferredencoding = _gp
        try:
            return mod._schtasks_encoding()
        finally:
            if _o1 is not None:
                _locale.getpreferredencoding = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
