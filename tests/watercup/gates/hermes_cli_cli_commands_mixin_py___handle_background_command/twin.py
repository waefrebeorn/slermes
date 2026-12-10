'''twin for batch295:_handle_background_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_background_command'
    C_FN = 'cc295_background_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, json as _j
        _calls = []
        _fake_gs = _types.ModuleType('hermes_cli.gateway_side')
        _fake_gs.connection_for = lambda s: 'CONN' if fx.get('connection') else None
        def _gstart(conn, sid, kind, prompt):
            _calls.append(['gateway_start', sid, kind, prompt])
            return (fx.get('task_id') or '', 'WAIT')
        _fake_gs.start = _gstart
        _saved_gs = _sys.modules.get('hermes_cli.gateway_side')
        _sys.modules['hermes_cli.gateway_side'] = _fake_gs
        _o = {}
        _o['cmd_arg'] = getattr(mod, '_command_arg', None)
        if _o['cmd_arg'] is not None:
            mod._command_arg = lambda cmd: fx.get('prompt') or ''
        _o['lines'] = getattr(mod, '_lines', None)
        if _o['lines'] is not None:
            mod._lines = lambda s: [s]
        _o['ellipsize'] = getattr(mod, '_ellipsize', None)
        if _o['ellipsize'] is not None:
            mod._ellipsize = lambda s, n: fx.get('ellipsized') or ''
        _o['t'] = getattr(mod, '_t', None)
        if _o['t'] is not None:
            mod._t = lambda k, **kw: k + ('|' + ','.join(f"{a}={b}" for a, b in kw.items()) if kw else '')
        _o['cp'] = getattr(mod, '_cp', None)
        if _o['cp'] is not None:
            mod._cp = lambda *a: _calls.append(['cp'] + list(a))
        class _Self(mod.CLICommandsMixin):
            def _start_background_worker(self, task_id, task_num, preview, wait):
                _calls.append(['start_worker', task_id, str(task_num), preview, wait])
        _self = _Self.__new__(_Self)
        _self._background_task_counter = int(fx.get('counter') or 0)
        _self.session_id = fx.get('session_id') or ''
        try:
            getattr(mod.CLICommandsMixin, '_handle_background_command')(_self, fx.get('cmd') or '')
            return _j.dumps(_calls)
        finally:
            if _saved_gs is None:
                _sys.modules.pop('hermes_cli.gateway_side', None)
            else:
                _sys.modules['hermes_cli.gateway_side'] = _saved_gs
            if _o.get('cmd_arg') is not None:
                mod._command_arg = _o['cmd_arg']
            if _o.get('lines') is not None:
                mod._lines = _o['lines']
            if _o.get('ellipsize') is not None:
                mod._ellipsize = _o['ellipsize']
            if _o.get('t') is not None:
                mod._t = _o['t']
            if _o.get('cp') is not None:
                mod._cp = _o['cp']

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
