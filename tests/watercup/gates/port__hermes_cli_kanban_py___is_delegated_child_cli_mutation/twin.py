'''twin for batch389:_is_delegated_child_cli_mutation.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban.py'
    PY_FN = '_is_delegated_child_cli_mutation'
    C_FN = 'cc389_is_delegated_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import agent.delegation_context as _dc
        _o1 = getattr(mod, '_DELEGATED_CHILD_DENIED_BOARD_ACTIONS', None)
        _o2 = getattr(mod, '_DELEGATED_CHILD_DENIED_ACTIONS', None)
        _o3 = getattr(_dc, 'kanban_path_is_fenced', None)
        _o4 = getattr(mod.kb, 'kanban_home', None)
        _o5 = getattr(mod.kb, 'kanban_db_path', None)
        if _o1 is not None:
            mod._DELEGATED_CHILD_DENIED_BOARD_ACTIONS = set(fx.get('denied_board') or [])
        if _o2 is not None:
            mod._DELEGATED_CHILD_DENIED_ACTIONS = set(fx.get('denied') or [])
        if _o3 is not None:
            _dc.kanban_path_is_fenced = lambda p: bool(fx.get('fenced_home')) if 'home' in str(p) else bool(fx.get('fenced_db'))
        if _o4 is not None:
            mod.kb.kanban_home = lambda: 'home-dir'
        if _o5 is not None:
            mod.kb.kanban_db_path = lambda board=None: 'db-path'
        _args = _types.SimpleNamespace(kanban_action=fx.get('kanban_action'), boards_action=fx.get('boards_action'))
        try:
            return str(mod._is_delegated_child_cli_mutation(_args))
        finally:
            if _o1 is not None:
                mod._DELEGATED_CHILD_DENIED_BOARD_ACTIONS = _o1
            if _o2 is not None:
                mod._DELEGATED_CHILD_DENIED_ACTIONS = _o2
            if _o3 is not None:
                _dc.kanban_path_is_fenced = _o3
            if _o4 is not None:
                mod.kb.kanban_home = _o4
            if _o5 is not None:
                mod.kb.kanban_db_path = _o5

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
