'''twin for batch399:_termux_bundled_skills_fingerprint.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/main.py'
    PY_FN = '_termux_bundled_skills_fingerprint'
    C_FN = 'cc399_fingerprint_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        from pathlib import Path as _Path
        _o1 = getattr(mod, '_read_git_revision_fingerprint', None)
        _o2 = getattr(mod, 'PROJECT_ROOT', None)
        _o3 = getattr(mod, '_termux_bundled_skills_fingerprint', None)
        if _o1 is not None:
            mod._read_git_revision_fingerprint = lambda root: fx.get('git_fp') or ''
        class _FakeDir(_Path):
            def stat(self):
                if fx.get('stat_raises'):
                    raise OSError('x')
                return _types.SimpleNamespace(st_mtime_ns=int(fx.get('mtime_ns') or 0), st_size=int(fx.get('size') or 0))
        _o4 = getattr(mod, 'Path', None)
        if _o4 is not None:
            mod.Path = _FakeDir
        if _o2 is not None:
            mod.PROJECT_ROOT = _FakeDir('C:/proj')
        import hermes_cli.version_info as _vi
        _o5 = getattr(_vi, 'get_version_info', None)
        if _o5 is not None:
            _vi.get_version_info = lambda: _types.SimpleNamespace(commit=fx.get('identity') or '', derived_version='')
        try:
            return mod._termux_bundled_skills_fingerprint()
        finally:
            if _o1 is not None:
                mod._read_git_revision_fingerprint = _o1
            if _o2 is not None:
                mod.PROJECT_ROOT = _o2
            if _o4 is not None:
                mod.Path = _o4
            if _o5 is not None:
                _vi.get_version_info = _o5

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
