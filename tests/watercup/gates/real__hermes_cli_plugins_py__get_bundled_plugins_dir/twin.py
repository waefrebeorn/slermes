'''twin for batch308:get_bundled_plugins_dir.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/plugins.py'
    PY_FN = 'get_bundled_plugins_dir'
    C_FN = 'cc308_bundled_dir_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, os as _os
        _fake = _types.ModuleType('hermes_cli._startup_fast')
        _fake.project_root_str = lambda: fx.get('root') or ''
        _saved = _sys.modules.get('hermes_cli._startup_fast')
        _sys.modules['hermes_cli._startup_fast'] = _fake
        _had = 'HERMES_BUNDLED_PLUGINS' in _os.environ
        _old = _os.environ.get('HERMES_BUNDLED_PLUGINS')
        if fx.get('env_val') is None:
            _os.environ.pop('HERMES_BUNDLED_PLUGINS', None)
        else:
            _os.environ['HERMES_BUNDLED_PLUGINS'] = fx.get('env_val')
        try:
            return str(mod.get_bundled_plugins_dir())
        finally:
            if _saved is None:
                _sys.modules.pop('hermes_cli._startup_fast', None)
            else:
                _sys.modules['hermes_cli._startup_fast'] = _saved
            if _had:
                _os.environ['HERMES_BUNDLED_PLUGINS'] = _old
            else:
                _os.environ.pop('HERMES_BUNDLED_PLUGINS', None)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
