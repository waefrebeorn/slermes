'''twin for batch303:_handle_goal_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_goal_command'
    C_FN = 'cc303_goal_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, json as _j
        _calls = []
        _fake_ga = _types.ModuleType('hermes_cli.gateway_automation')
        def _dispatch(mgr, arg, authorize_gate=None, progress=None, last_user_message=None):
            _calls.append(['dispatch_goal', arg, last_user_message])
            _out = '\n'.join(fx.get('output_lines') or [])
            return _types.SimpleNamespace(output=_out, prompt=fx.get('prompt'), kickoff=bool(fx.get('kickoff')))
        _fake_ga.dispatch_goal_command = _dispatch
        _saved_ga = _sys.modules.get('hermes_cli.gateway_automation')
        _sys.modules['hermes_cli.gateway_automation'] = _fake_ga
        _fake_goals = _types.ModuleType('hermes_cli.goals')
        _fake_goals.last_user_message_content = lambda hist: fx.get('last_msg')
        _saved_goals = _sys.modules.get('hermes_cli.goals')
        _sys.modules['hermes_cli.goals'] = _fake_goals
        _o = {}
        _o['cmd_arg'] = getattr(mod, '_command_arg', None)
        if _o['cmd_arg'] is not None:
            mod._command_arg = lambda cmd: fx.get('arg') or ''
        _o['t'] = getattr(mod, '_t', None)
        if _o['t'] is not None:
            mod._t = lambda k, **kw: k
        _o['dim'] = getattr(mod, '_dim_line', None)
        if _o['dim'] is not None:
            mod._dim_line = lambda s: f"DIM({s})"
        _o['cp'] = getattr(mod, '_cp', None)
        if _o['cp'] is not None:
            mod._cp = lambda *a: _calls.append(['cp'] + list(a))
        class _Self(mod.CLICommandsMixin):
            def _session_manager(self, getter, label):
                return 'MGR' if fx.get('mgr_present') else None
            def _kick_goal(self, prompt):
                _calls.append(['kick_goal', prompt])
                return bool(fx.get('queued'))
        _self = _Self.__new__(_Self)
        _self.conversation_history = []
        _self._get_goal_manager = lambda: 'MGR'
        try:
            getattr(mod.CLICommandsMixin, '_handle_goal_command')(_self, fx.get('cmd') or '')
            return _j.dumps(_calls)
        finally:
            if _saved_ga is None:
                _sys.modules.pop('hermes_cli.gateway_automation', None)
            else:
                _sys.modules['hermes_cli.gateway_automation'] = _saved_ga
            if _saved_goals is None:
                _sys.modules.pop('hermes_cli.goals', None)
            else:
                _sys.modules['hermes_cli.goals'] = _saved_goals
            if _o.get('cmd_arg') is not None:
                mod._command_arg = _o['cmd_arg']
            if _o.get('t') is not None:
                mod._t = _o['t']
            if _o.get('dim') is not None:
                mod._dim_line = _o['dim']
            if _o.get('cp') is not None:
                mod._cp = _o['cp']

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
