'''twin for batch258:get_current_board.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db.py'
    PY_FN = 'get_current_board'
    C_FN = 'cc258_get_current_board_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os, pathlib as _pl, shutil as _shutil
        _root = _pl.Path('C:/Users/eman5/AppData/Local/hermes/cache/scratch/currboard258')
        if _root.exists():
            _shutil.rmtree(_root)
        _root.mkdir(parents=True, exist_ok=True)
        _cur = _root / 'current'
        if fx.get('current_text') is not None:
            _cur.write_text(fx.get('current_text'), encoding='utf-8')
        _var = getattr(mod, '_CURRENT_BOARD_OVERRIDE', None)
        _tok = _var.set(fx.get('override')) if _var is not None else None
        _had = 'HERMES_KANBAN_BOARD' in _os.environ
        _old = _os.environ.get('HERMES_KANBAN_BOARD')
        if fx.get('env_board') is None:
            _os.environ.pop('HERMES_KANBAN_BOARD', None)
        else:
            _os.environ['HERMES_KANBAN_BOARD'] = fx.get('env_board')
        _o1 = getattr(mod, 'current_board_path', None)
        _o2 = getattr(mod, 'board_exists', None)
        _o3 = getattr(mod, 'read_board_metadata', None)
        if _o1 is not None:
            mod.current_board_path = lambda: _cur
        if _o2 is not None:
            mod.board_exists = lambda slug: slug in (fx.get('exists_boards') or [])
        if _o3 is not None:
            mod.read_board_metadata = lambda slug: {'archived': slug in (fx.get('archived_boards') or [])}
        try:
            return mod.get_current_board()
        finally:
            if _var is not None and _tok is not None:
                _var.reset(_tok)
            if _had:
                _os.environ['HERMES_KANBAN_BOARD'] = _old
            else:
                _os.environ.pop('HERMES_KANBAN_BOARD', None)
            if _o1 is not None:
                mod.current_board_path = _o1
            if _o2 is not None:
                mod.board_exists = _o2
            if _o3 is not None:
                mod.read_board_metadata = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
