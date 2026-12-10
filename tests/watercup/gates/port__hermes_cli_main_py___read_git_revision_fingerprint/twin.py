'''twin for batch246:_read_git_revision_fingerprint.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/main.py'
    PY_FN = '_read_git_revision_fingerprint'
    C_FN = 'cc246_git_fingerprint_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl, shutil as _shutil
        _root = _pl.Path(fx.get('root') or '')
        if _root.exists():
            _shutil.rmtree(_root)
        _root.mkdir(parents=True, exist_ok=True)
        _gitdir_name = fx.get('gitdir_name') or 'actual_gitdir'
        if fx.get('git_file_text') is not None:
            (_root / '.git').write_text(fx.get('git_file_text'), encoding='utf-8')
            _gitdir = _root / _gitdir_name
        else:
            _gitdir = _root / '.git'
        _gitdir.mkdir(parents=True, exist_ok=True)
        if fx.get('commondir_rel') is not None:
            (_gitdir / 'commondir').write_text(fx.get('commondir_rel'), encoding='utf-8')
            _common = (_gitdir / fx.get('commondir_rel').strip()).resolve()
        else:
            _common = _gitdir
        _common.mkdir(parents=True, exist_ok=True)
        if not fx.get('head_missing'):
            (_gitdir / 'HEAD').write_text(fx.get('head_text') or '', encoding='utf-8')
        for _rel, _txt in (fx.get('loose_gitdir') or {}).items():
            _p = _gitdir / _rel
            _p.parent.mkdir(parents=True, exist_ok=True)
            _p.write_text(_txt, encoding='utf-8')
        for _rel, _txt in (fx.get('loose_common') or {}).items():
            _p = _common / _rel
            _p.parent.mkdir(parents=True, exist_ok=True)
            _p.write_text(_txt, encoding='utf-8')
        if fx.get('packed_text') is not None:
            (_common / 'packed-refs').write_text(fx.get('packed_text'), encoding='utf-8')
        _r = mod._read_git_revision_fingerprint(_root)
        return str(_r) if _r is not None else 'None'

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
