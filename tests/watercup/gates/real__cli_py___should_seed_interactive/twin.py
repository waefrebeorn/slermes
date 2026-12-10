'''twin for batch373:_should_seed_interactive.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'cli.py'
    PY_FN = '_should_seed_interactive'
    C_FN = 'cc373_should_seed_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys
        _o1 = getattr(mod, 'launched_by_hermes_turn', None)
        if _o1 is not None:
            mod.launched_by_hermes_turn = lambda: bool(fx.get('launched'))
        class _Stream:
            def __init__(self, tty, raises):
                self._tty = tty
                self._raises = raises
            def isatty(self):
                if self._raises:
                    raise RuntimeError('x')
                return self._tty
        _old_in, _old_out = _sys.stdin, _sys.stdout
        _sys.stdin = _Stream(bool(fx.get('stdin_tty')), bool(fx.get('tty_raises')))
        _sys.stdout = _Stream(bool(fx.get('stdout_tty')), bool(fx.get('tty_raises')))
        try:
            return str(mod._should_seed_interactive('q' if fx.get('has_query') else None, 'img' if fx.get('has_image') else None, bool(fx.get('quiet')), bool(fx.get('oneshot'))))
        finally:
            _sys.stdin, _sys.stdout = _old_in, _old_out
            if _o1 is not None:
                mod.launched_by_hermes_turn = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
