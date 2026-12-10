'''twin for batch299:_handle_resume_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_resume_command'
    C_FN = 'cc299_resume_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, json as _j, copy as _copy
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
        if _o['t'] is not None:
            mod._t = _tk
        _o['cp'] = getattr(mod, '_cp', None)
        if _o['cp'] is not None:
            mod._cp = lambda *a: _calls.append(['cp'] + list(a))
        _o['cmd_arg'] = getattr(mod, '_command_arg', None)
        if _o['cmd_arg'] is not None:
            mod._command_arg = lambda cmd: fx.get('target') or ''
        class _Self(mod.CLICommandsMixin):
            def _show_recent_sessions(self, reason=None):
                _calls.append(['show_recent', reason])
                return bool(fx.get('show_recent'))
            def _list_recent_sessions(self, limit=10):
                _calls.append(['list_recent', str(limit)])
                return _copy.deepcopy(fx.get('recent') or [])
        _self = _Self.__new__(_Self)
        _self._agent_running = bool(fx.get('running'))
        try:
            getattr(mod.CLICommandsMixin, '_handle_resume_command')(_self, fx.get('cmd') or '')
            _pending = getattr(_self, '_pending_resume_sessions', None)
            _pend_s = _j.dumps(_pending) if _pending is not None else 'None'
            if fx.get('show_recent') and not fx.get('running') and not (fx.get('target') or ''):
                _pend_s = _j.dumps(getattr(_self, '_pending_resume_sessions', None))
            return f"{_pend_s}|{_j.dumps(_calls)}"
        finally:
            if _saved_cli is None:
                _sys.modules.pop('cli', None)
            else:
                _sys.modules['cli'] = _saved_cli
            if _o.get('t') is not None:
                mod._t = _o['t']
            if _o.get('cp') is not None:
                mod._cp = _o['cp']
            if _o.get('cmd_arg') is not None:
                mod._command_arg = _o['cmd_arg']

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
