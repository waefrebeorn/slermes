'''twin for batch362:_wants_tui_early.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/main.py'
    PY_FN = '_wants_tui_early'
    C_FN = 'cc362_wants_tui_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os, sys as _sys
        _o1 = getattr(mod, '_config_default_interface_early', None)
        if _o1 is not None:
            mod._config_default_interface_early = lambda: fx.get('config_iface') or ''
        _saved_env = _os.environ.get('HERMES_TUI')
        if fx.get('env_tui') is None:
            _os.environ.pop('HERMES_TUI', None)
        else:
            _os.environ['HERMES_TUI'] = fx.get('env_tui')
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
            return str(mod._wants_tui_early(list(fx.get('argv') or [])))
        finally:
            _sys.stdin, _sys.stdout = _old_in, _old_out
            if _saved_env is None:
                _os.environ.pop('HERMES_TUI', None)
            else:
                _os.environ['HERMES_TUI'] = _saved_env
            if _o1 is not None:
                mod._config_default_interface_early = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
