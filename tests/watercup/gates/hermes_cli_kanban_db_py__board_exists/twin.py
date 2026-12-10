'''twin for batch260:board_exists.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db.py'
    PY_FN = 'board_exists'
    C_FN = 'cc260_board_exists_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl, shutil as _shutil
        import pathlib as _pl
        _o_home = getattr(mod, 'kanban_home', None)
        if _o_home is not None:
            mod.kanban_home = lambda: _pl.Path(fx.get('home') or '')
        _root = _pl.Path(fx.get('home') or '')
        if _root.exists():
            _shutil.rmtree(_root)
        _root.mkdir(parents=True, exist_ok=True)
        try:
            _norm = mod._slug_or_default(fx.get('board'))
        except Exception as e:
            _norm = None
            _err = f"ERROR:{type(e).__name__}"
        else:
            _err = None
        if _err is not None:
            if _o_home is not None:
                mod.kanban_home = _o_home
            return _err
        _bd = _root / 'kanban' / 'boards' / _norm
        _bd.mkdir(parents=True, exist_ok=True)
        if fx.get('has_board_json'):
            (_bd / 'board.json').write_text('{}', encoding='utf-8')
        try:
            return str(mod.board_exists(fx.get('board')))
        finally:
            if _o_home is not None:
                mod.kanban_home = _o_home

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
