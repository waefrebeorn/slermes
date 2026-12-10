'''twin for batch276:_read_project_version.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_maint.py'
    PY_FN = '_read_project_version'
    C_FN = 'cc276_read_project_version_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, pathlib as _pl, shutil as _shutil
        import hermes_cli.update_cmd as _uc
        _root = _pl.Path('C:/Users/eman5/AppData/Local/hermes/cache/scratch/projver276')
        if _root.exists():
            _shutil.rmtree(_root)
        _root.mkdir(parents=True, exist_ok=True)
        if fx.get('toml_text') is not None:
            (_root / 'pyproject.toml').write_text(fx.get('toml_text'), encoding='utf-8')
        _o1 = getattr(_uc, '_m', None)
        if _o1 is not None:
            _uc._m = lambda: _types.SimpleNamespace(PROJECT_ROOT=_root)
        try:
            _r = mod._read_project_version()
            return str(_r) if _r is not None else 'None'
        finally:
            if _o1 is not None:
                _uc._m = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
