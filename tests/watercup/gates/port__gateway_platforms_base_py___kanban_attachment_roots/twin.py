'''twin for batch232:_kanban_attachment_roots.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base_kanban_media.py'
    PY_FN = '_kanban_attachment_roots'
    C_FN = 'cc232_kanban_roots_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j, os as _os, pathlib as _pl, shutil as _shutil
        _bkm = mod._kanban_attachment_roots.__module__ if hasattr(mod._kanban_attachment_roots, '__module__') else 'gateway.platforms.base_kanban_media'
        import importlib as _il
        _km = _il.import_module('gateway.platforms.base_kanban_media')
        _root = _pl.Path(fx.get('kanban_root') or '')
        if _root.exists():
            _shutil.rmtree(_root)
        _root.mkdir(parents=True, exist_ok=True)
        _bdir = _root.parent / 'boards'
        _bdir.mkdir(parents=True, exist_ok=True)
        _paths = []
        for _b in (fx.get('boards') or []):
            _p = _bdir / (_b.get('name') or '')
            _p.mkdir(parents=True, exist_ok=True)
            if _b.get('has_db'):
                (_p / 'kanban.db').write_text('', encoding='utf-8')
            if _b.get('is_symlink'):
                try:
                    _os.symlink(_p, _bdir / ((_b.get('name') or '') + '-link'))
                    _paths.append(_bdir / ((_b.get('name') or '') + '-link'))
                    continue
                except Exception:
                    pass
            _paths.append(_p)
        _o1 = _km._kanban_root
        _o2 = _km._kanban_board_dirs
        _km._kanban_root = lambda: _root
        _km._kanban_board_dirs = lambda: list(_paths)
        _had = 'HERMES_KANBAN_ATTACHMENTS_ROOT' in _os.environ
        _old = _os.environ.get('HERMES_KANBAN_ATTACHMENTS_ROOT')
        _os.environ['HERMES_KANBAN_ATTACHMENTS_ROOT'] = fx.get('env_override') or ''
        try:
            return _j.dumps([str(p) for p in mod._kanban_attachment_roots()], sort_keys=True)
        finally:
            _km._kanban_root = _o1
            _km._kanban_board_dirs = _o2
            if _had:
                _os.environ['HERMES_KANBAN_ATTACHMENTS_ROOT'] = _old
            else:
                _os.environ.pop('HERMES_KANBAN_ATTACHMENTS_ROOT', None)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
