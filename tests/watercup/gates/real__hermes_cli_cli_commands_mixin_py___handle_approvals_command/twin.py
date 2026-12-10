'''twin for batch286:_handle_approvals_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_approvals_command'
    C_FN = 'cc286_approvals_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, json as _j
        _calls = []
        _fake = _types.ModuleType('hermes_cli.approval_mode')
        def _run(arg):
            _calls.append(['run', arg])
            return _types.SimpleNamespace(message=fx.get('message') or '')
        _fake.run_approval_mode_command = _run
        _saved = _sys.modules.get('hermes_cli.approval_mode')
        _sys.modules['hermes_cli.approval_mode'] = _fake
        _cp_calls = []
        _o2 = getattr(mod, '_cp', None)
        if _o2 is not None:
            mod._cp = lambda s: _cp_calls.append(['cp', s])
        class _Self:
            pass
        try:
            getattr(mod.CLICommandsMixin, '_handle_approvals_command')(_Self(), fx.get('cmd') or '')
            return _j.dumps(_cp_calls)
        finally:
            if _saved is None:
                _sys.modules.pop('hermes_cli.approval_mode', None)
            else:
                _sys.modules['hermes_cli.approval_mode'] = _saved
            if _o2 is not None:
                mod._cp = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
