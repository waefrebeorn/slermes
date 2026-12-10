'''twin for batch244:_is_tui_chat_launch.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/main.py'
    PY_FN = '_is_tui_chat_launch'
    C_FN = 'cc244_is_tui_launch_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, os as _os
        _args = _types.SimpleNamespace(**(fx.get('args') or {}))
        _o1 = getattr(mod, '_resolve_use_tui', None)
        if _o1 is not None:
            mod._resolve_use_tui = lambda a: bool(fx.get('resolve_tui'))
        _had = 'HERMES_TUI' in _os.environ
        _old = _os.environ.get('HERMES_TUI')
        if fx.get('env_tui') is None:
            _os.environ.pop('HERMES_TUI', None)
        else:
            _os.environ['HERMES_TUI'] = fx.get('env_tui')
        try:
            return str(mod._is_tui_chat_launch(_args))
        finally:
            if _o1 is not None:
                mod._resolve_use_tui = _o1
            if _had:
                _os.environ['HERMES_TUI'] = _old
            else:
                _os.environ.pop('HERMES_TUI', None)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
