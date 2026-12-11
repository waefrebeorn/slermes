'''twin for batch438:_exit_after_oneshot.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/main.py'
    PY_FN = '_exit_after_oneshot'
    C_FN = 'cc438_exit_after_oneshot_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os
        _cap = {}
        class _Exit(BaseException):
            pass
        def _fake_exit(code):
            _cap['code'] = code
            raise _Exit()
        _o_exit = _os._exit
        _os._exit = _fake_exit
        _cp = __import__('hermes_cli.cpu_profile', fromlist=['write_cpu_profile'])
        _o_cp = getattr(_cp, 'write_cpu_profile', None)
        _cp.write_cpu_profile = lambda: None
        _kind = fx.get('rc_kind') or 'int'
        _rc = int(fx.get('rc') or 0) if _kind == 'int' else (None if _kind == 'none' else 'x')
        try:
            mod._exit_after_oneshot(_rc)
        except _Exit:
            pass
        finally:
            _os._exit = _o_exit
            if _o_cp is not None:
                _cp.write_cpu_profile = _o_cp
        return str(_cap.get('code'))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
