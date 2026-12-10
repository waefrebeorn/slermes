'''twin for batch260:clear_current_board.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db.py'
    PY_FN = 'clear_current_board'
    C_FN = 'cc260_clear_current_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, pathlib as _pl, shutil as _shutil
        _saved_dc = _sys.modules.get('agent.delegation_context')
        _fake_dc = _types.ModuleType('agent.delegation_context')
        _fake_dc.kanban_path_is_fenced = lambda path: bool(fx.get('fenced'))
        _sys.modules['agent.delegation_context'] = _fake_dc
        import pathlib as _pl
        _o_home = getattr(mod, 'kanban_home', None)
        if _o_home is not None:
            mod.kanban_home = lambda: _pl.Path(fx.get('home') or '')
        _root = _pl.Path(fx.get('home') or '')
        if _root.exists():
            _shutil.rmtree(_root)
        _path = _root / 'kanban' / 'current'
        _path.parent.mkdir(parents=True, exist_ok=True)
        if fx.get('exists_before'):
            _path.write_text('work\n', encoding='utf-8')
        _o1 = getattr(mod, 'current_board_path', None)
        if _o1 is not None:
            mod.current_board_path = lambda: _path
        try:
            try:
                mod.clear_current_board()
                _err = 'None'
            except Exception as e:
                _err = f"ERROR:{type(e).__name__}"
            return f"{_path.exists()}|{_err}"
        finally:
            if _o1 is not None:
                mod.current_board_path = _o1
            if _o_home is not None:
                mod.kanban_home = _o_home
            if _saved_dc is None:
                _sys.modules.pop('agent.delegation_context', None)
            else:
                _sys.modules['agent.delegation_context'] = _saved_dc

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
