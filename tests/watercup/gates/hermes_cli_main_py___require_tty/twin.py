'''twin for batch441:_require_tty.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/main.py'
    PY_FN = '_require_tty'
    C_FN = 'cc441_require_tty_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _o_stdin=_sys.stdin; _o_exit=_sys.exit
        _cap={}
        class _SE(BaseException): pass
        def _fake_exit(code=None):
            _cap['code']=code; raise _SE()
        _sys.stdin=_types.SimpleNamespace(isatty=lambda: bool(fx.get('isatty')))
        _sys.exit=_fake_exit
        try:
            mod._require_tty('chat'); return ''
        except _SE:
            return f"EXIT{_cap.get('code')}"
        finally:
            _sys.stdin=_o_stdin; _sys.exit=_o_exit

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
