'''twin for batch368:boards_root.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db.py'
    PY_FN = 'boards_root'
    C_FN = 'cc368_boards_root_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from pathlib import Path as _Path
        _kb = getattr(mod, '_kb', mod)
        _o1 = getattr(mod, 'kanban_home', None)
        _o2 = getattr(_kb, 'kanban_home', None)
        if _o1 is not None:
            mod.kanban_home = lambda: _Path(fx.get('home') or '')
        if _o2 is not None:
            _kb.kanban_home = lambda: _Path(fx.get('home') or '')
        try:
            return str(mod.boards_root())
        finally:
            if _o1 is not None:
                mod.kanban_home = _o1
            if _o2 is not None:
                _kb.kanban_home = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
