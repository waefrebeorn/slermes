'''twin for batch368:board_metadata_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db_boards.py'
    PY_FN = 'board_metadata_path'
    C_FN = 'cc368_board_metadata_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from pathlib import Path as _Path
        _kb = getattr(mod, '_kb', mod)
        _o1 = getattr(_kb, '_slug_or_default', None)
        _o2 = getattr(_kb, 'board_dir', None)
        _o3 = getattr(mod, '_slug_or_default', None)
        _o4 = getattr(mod, 'board_dir', None)
        if _o1 is not None:
            _kb._slug_or_default = lambda board: fx.get('slug') or ''
        if _o2 is not None:
            _kb.board_dir = lambda slug: _Path(fx.get('board_dir') or '')
        if _o3 is not None:
            mod._slug_or_default = lambda board: fx.get('slug') or ''
        if _o4 is not None:
            mod.board_dir = lambda slug: _Path(fx.get('board_dir') or '')
        try:
            return str(mod.board_metadata_path(fx.get('board')))
        finally:
            if _o1 is not None:
                _kb._slug_or_default = _o1
            if _o2 is not None:
                _kb.board_dir = _o2
            if _o3 is not None:
                mod._slug_or_default = _o3
            if _o4 is not None:
                mod.board_dir = _o4

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
