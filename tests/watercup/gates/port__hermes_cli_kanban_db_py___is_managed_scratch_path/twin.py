'''twin for batch84:_is_managed_scratch_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db_workspace.py'
    PY_FN = '_is_managed_scratch_path'
    C_FN = 'kd84_is_managed_scratch_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import os as _os
        from pathlib import Path as _Path
        import hermes_cli.kanban_db_workspace as _ws
        import hermes_cli.kanban_db as _kb
        def _nmap(m):
            return {str(_Path(k)): str(_Path(v)) for k, v in (m or {}).items()}
        _rmap = _nmap(fx.get('resolve_map'))
        _lmap = _nmap(fx.get('lex_map'))
        _orig_resolve = _Path.resolve
        _orig_iterdir = _Path.iterdir
        _orig_isdir = _Path.is_dir
        _orig_lex = _ws._lexical_path
        _orig_home = _kb.kanban_home
        _k = 'HERMES_KANBAN_WORKSPACES_ROOT'
        _had = _k in _os.environ
        _oldenv = _os.environ.get(_k)
        _boards_dir = str(_Path(fx.get('home') or '') / 'kanban' / 'boards') if fx.get('home') else None
        _dirset = set()
        for _b in fx.get('boards') or []:
            if _b.get('is_dir') and fx.get('home'):
                _dirset.add(str(_Path(fx.get('home')) / 'kanban' / 'boards' / _b.get('name')))
        def _fake_resolve(self, strict=False):
            if fx.get('resolve_raises') and str(self) == str(_Path(fx.get('path') or '')):
                raise OSError('resolvefail')
            return _Path(_rmap.get(str(self), str(self)))
        def _fake_iterdir(self):
            if _boards_dir is not None and str(self) == _boards_dir:
                return iter([_Path(self) / _b.get('name') for _b in (fx.get('boards') or [])])
            return _orig_iterdir(self)
        def _fake_isdir(self):
            if str(self) in _dirset:
                return True
            return _orig_isdir(self)
        _Path.resolve = _fake_resolve
        _Path.iterdir = _fake_iterdir
        _Path.is_dir = _fake_isdir
        _ws._lexical_path = lambda p: _Path(_lmap.get(str(_Path(p)), str(_Path(p))))
        def _fake_home():
            if fx.get('home_raises'):
                raise OSError('homefail')
            return _Path(fx.get('home') or '')
        _kb.kanban_home = _fake_home
        try:
            if fx.get('override') is None:
                _os.environ.pop(_k, None)
            else:
                _os.environ[_k] = fx.get('override')
            return str(self._mod._is_managed_scratch_path(_Path(fx.get('path') or '')))
        finally:
            _Path.resolve = _orig_resolve
            _Path.iterdir = _orig_iterdir
            _Path.is_dir = _orig_isdir
            _ws._lexical_path = _orig_lex
            _kb.kanban_home = _orig_home
            if _had:
                _os.environ[_k] = _oldenv
            else:
                _os.environ.pop(_k, None)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
