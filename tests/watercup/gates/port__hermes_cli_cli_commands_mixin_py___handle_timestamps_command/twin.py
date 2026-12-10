'''twin for batch285:_handle_timestamps_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_timestamps_command'
    C_FN = 'cc285_timestamps_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        def _cmd_arg(cmd, lower=False):
            parts = (cmd or '').strip().split()
            a = parts[1] if len(parts) > 1 else ''
            return a.lower() if lower else a
        _o1 = getattr(mod, '_command_arg', None)
        _o2 = getattr(mod, '_t', None)
        if _o1 is not None:
            mod._command_arg = _cmd_arg
        if _o2 is not None:
            mod._t = lambda k, **kw: k
        _calls = []
        class _Self:
            def __init__(self):
                self.show_timestamps = bool(fx.get('current'))
            def _toggle_setting(self, arg, current, **kw):
                _calls.append([arg, current, kw.get('usage'), kw.get('status_line'), kw.get('config_key'), kw.get('label'), kw.get('failed')])
        _self = _Self()
        _fn = getattr(mod, '_handle_timestamps_command', None)
        _clsfn = getattr(getattr(mod, 'CLICommandsMixin', None), '_handle_timestamps_command', None)
        try:
            if _clsfn is not None:
                _clsfn(_self, fx.get('cmd') or '')
            else:
                _fn(_self, fx.get('cmd') or '')
            return f"{_self.show_timestamps}|{_j.dumps(_calls)}"
        finally:
            if _o1 is not None:
                mod._command_arg = _o1
            if _o2 is not None:
                mod._t = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
