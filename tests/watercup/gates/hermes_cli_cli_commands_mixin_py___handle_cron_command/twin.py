'''twin for batch301:_handle_cron_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_cron_command'
    C_FN = 'cc301_cron_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, json as _j, copy as _copy
        _calls = []
        _fake = _types.ModuleType('hermes_cli.cli_cron_lines')
        def _lines(arg):
            _calls.append(['cron_command_lines', arg])
            return _copy.deepcopy(fx.get('lines') or [])
        _fake.cron_command_lines = _lines
        _saved = _sys.modules.get('hermes_cli.cli_cron_lines')
        _sys.modules['hermes_cli.cli_cron_lines'] = _fake
        _o = {}
        _o['cmd_arg'] = getattr(mod, '_command_arg', None)
        if _o['cmd_arg'] is not None:
            mod._command_arg = lambda cmd: fx.get('arg') or ''
        _o['pr'] = getattr(mod, '_pr', None)
        if _o['pr'] is not None:
            mod._pr = lambda *a: _calls.append(['pr'] + list(a))
        try:
            getattr(mod.CLICommandsMixin, '_handle_cron_command')(object(), fx.get('cmd') or '')
            return _j.dumps(_calls)
        finally:
            if _saved is None:
                _sys.modules.pop('hermes_cli.cli_cron_lines', None)
            else:
                _sys.modules['hermes_cli.cli_cron_lines'] = _saved
            if _o.get('cmd_arg') is not None:
                mod._command_arg = _o['cmd_arg']
            if _o.get('pr') is not None:
                mod._pr = _o['pr']

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
