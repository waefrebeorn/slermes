'''twin for batch327:_stable_gateway_working_dir.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway_windows.py'
    PY_FN = '_stable_gateway_working_dir'
    C_FN = 'cc327_stable_workdir_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, pathlib as _pl, shutil as _shutil
        _root = _pl.Path('C:/Users/eman5/AppData/Local/hermes/cache/scratch/stable327')
        if _root.exists():
            _shutil.rmtree(_root)
        _root.mkdir(parents=True, exist_ok=True)
        _fake = _types.ModuleType('hermes_cli.config')
        _fake.get_hermes_home = lambda: _pl.Path(fx.get('cfg_home') or '')
        _saved = _sys.modules.get('hermes_cli.config')
        _sys.modules['hermes_cli.config'] = _fake
        try:
            _arg = None
            if fx.get('home_arg'):
                _arg = _root if fx.get('home_is_dir') else (_root / 'missing')
            return mod._stable_gateway_working_dir(_pl.Path(fx.get('project_root') or ''), _arg)
        finally:
            if _saved is None:
                _sys.modules.pop('hermes_cli.config', None)
            else:
                _sys.modules['hermes_cli.config'] = _saved

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
