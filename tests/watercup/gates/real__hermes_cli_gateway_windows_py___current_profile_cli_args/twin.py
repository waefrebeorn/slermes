'''twin for batch428:_current_profile_cli_args.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway_windows.py'
    PY_FN = '_current_profile_cli_args'
    C_FN = 'cc428_profile_cli_args_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _gw = __import__('hermes_cli.gateway', fromlist=['_profile_arg'])
        _o1 = getattr(_gw, '_profile_arg', None)
        _gw._profile_arg = lambda: fx.get('profile_arg')
        try:
            return _j.dumps(mod._current_profile_cli_args())
        finally:
            if _o1 is not None:
                _gw._profile_arg = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
