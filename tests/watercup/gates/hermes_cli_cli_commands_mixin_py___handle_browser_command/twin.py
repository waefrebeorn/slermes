'''twin for batch302:_handle_browser_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_browser_command'
    C_FN = 'cc302_browser_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _calls = []
        def _tk(k, **kw):
            if kw:
                return k + '|' + ','.join(f"{a}={b}" for a, b in kw.items())
            return k
        _o = {}
        _o['t'] = getattr(mod, '_t', None)
        if _o['t'] is not None:
            mod._t = _tk
        _o['cmd_arg'] = getattr(mod, '_command_arg', None)
        if _o['cmd_arg'] is not None:
            mod._command_arg = lambda cmd: fx.get('arg') or ''
        _o['say_block'] = getattr(mod, '_say_block', None)
        if _o['say_block'] is not None:
            mod._say_block = lambda *a: _calls.append(['say_block'] + list(a))
        _o['subs'] = getattr(mod, '_BROWSER_SUBCOMMANDS', None)
        if _o['subs'] is not None:
            mod._BROWSER_SUBCOMMANDS = {}
        try:
            getattr(mod.CLICommandsMixin, '_handle_browser_command')(object(), fx.get('cmd') or '')
            return _j.dumps(_calls)
        finally:
            if _o.get('t') is not None:
                mod._t = _o['t']
            if _o.get('cmd_arg') is not None:
                mod._command_arg = _o['cmd_arg']
            if _o.get('say_block') is not None:
                mod._say_block = _o['say_block']
            if _o.get('subs') is not None:
                mod._BROWSER_SUBCOMMANDS = _o['subs']

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
