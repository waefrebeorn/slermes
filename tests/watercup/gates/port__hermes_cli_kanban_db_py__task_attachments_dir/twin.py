'''twin for batch259:task_attachments_dir.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db.py'
    PY_FN = 'task_attachments_dir'
    C_FN = 'cc259_task_attachments_dir_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os, pathlib as _pl, sys as _sys, types as _types
        _o_home = getattr(mod, 'kanban_home', None)
        if _o_home is not None:
            mod.kanban_home = lambda: _pl.Path(fx.get('home') or '')
        _var = getattr(mod, '_CURRENT_BOARD_OVERRIDE', None)
        _tok = _var.set(fx.get('override_ctx')) if _var is not None else None
        _pvar = getattr(mod, '_PIN_FIRST_BOARD_RESOLUTION', None)
        _ptok = _pvar.set(bool(fx.get('pin_first'))) if _pvar is not None else None
        _saved_dc = _sys.modules.get('agent.delegation_context')
        _fake_dc = _types.ModuleType('agent.delegation_context')
        _fake_dc.explicit_board_intent_is_pinned = lambda: bool(fx.get('intent_pinned'))
        _sys.modules['agent.delegation_context'] = _fake_dc
        _o_cur = getattr(mod, 'get_current_board', None)
        if _o_cur is not None:
            mod.get_current_board = lambda: fx.get('current_board') or 'default'
        _ENVKEYS = ('HERMES_KANBAN_ATTACHMENTS_ROOT', 'HERMES_KANBAN_DB', 'HERMES_KANBAN_WORKSPACES_ROOT')
        _env_saved = {k: _os.environ.get(k) for k in _ENVKEYS}
        for _k in _ENVKEYS:
            _os.environ.pop(_k, None)
        _os.environ['HERMES_KANBAN_ATTACHMENTS_ROOT'] = fx.get('env_pin') or ''
        try:
            return str(mod.task_attachments_dir(fx.get('task_id') or '', board=fx.get('board')))
        finally:
            if _o_home is not None:
                mod.kanban_home = _o_home
            if _var is not None and _tok is not None:
                _var.reset(_tok)
            if _pvar is not None and _ptok is not None:
                _pvar.reset(_ptok)
            if _saved_dc is None:
                _sys.modules.pop('agent.delegation_context', None)
            else:
                _sys.modules['agent.delegation_context'] = _saved_dc
            if _o_cur is not None:
                mod.get_current_board = _o_cur
            for _k in _ENVKEYS:
                if _env_saved[_k] is None:
                    _os.environ.pop(_k, None)
                else:
                    _os.environ[_k] = _env_saved[_k]

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
