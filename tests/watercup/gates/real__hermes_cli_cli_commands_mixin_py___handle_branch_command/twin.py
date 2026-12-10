'''twin for batch300:_handle_branch_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_branch_command'
    C_FN = 'cc300_branch_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, json as _j
        _calls = []
        _fake_cli = _types.ModuleType('cli')
        _fake_cli._sync_process_session_id = lambda *a, **kw: None
        _saved_cli = _sys.modules.get('cli')
        _sys.modules['cli'] = _fake_cli
        def _tk(k, **kw):
            if kw:
                return k + '|' + ','.join(f"{a}={b}" for a, b in kw.items())
            return k
        _o = {}
        _o['t'] = getattr(mod, '_t', None)
        _o['gt'] = getattr(mod, '_gt', None)
        _o['cp'] = getattr(mod, '_cp', None)
        _o['db_line'] = getattr(mod, '_db_unavailable_line', None)
        if _o['t'] is not None:
            mod._t = _tk
        if _o['gt'] is not None:
            mod._gt = _tk
        if _o['cp'] is not None:
            mod._cp = lambda *a: _calls.append(['cp'] + list(a))
        if _o['db_line'] is not None:
            mod._db_unavailable_line = lambda: fx.get('db_line') or ''
        class _Self(mod.CLICommandsMixin):
            pass
        _self = _Self.__new__(_Self)
        _self._agent_running = bool(fx.get('running'))
        _self.conversation_history = [{}] if fx.get('has_history') else []
        _self._session_db = object() if fx.get('has_db') else None
        try:
            try:
                getattr(mod.CLICommandsMixin, '_handle_branch_command')(_self, fx.get('cmd') or '')
            except Exception:
                _calls.append(['proceed'])
            return _j.dumps(_calls)
        finally:
            if _saved_cli is None:
                _sys.modules.pop('cli', None)
            else:
                _sys.modules['cli'] = _saved_cli
            if _o.get('t') is not None:
                mod._t = _o['t']
            if _o.get('gt') is not None:
                mod._gt = _o['gt']
            if _o.get('cp') is not None:
                mod._cp = _o['cp']
            if _o.get('db_line') is not None:
                mod._db_unavailable_line = _o['db_line']

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
