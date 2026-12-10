'''twin for batch286:_handle_footer_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_footer_command'
    C_FN = 'cc286_footer_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j, copy as _copy
        import hermes_cli.config as _cfg
        def _cmd_arg(cmd, lower=False):
            parts = (cmd or '').strip().split()
            a = parts[1] if len(parts) > 1 else ''
            return a.lower() if lower else a
        _o1 = getattr(_cfg, 'load_config', None)
        if _o1 is not None:
            _cfg.load_config = lambda: _copy.deepcopy(fx.get('cfg'))
        _o2 = getattr(mod, '_command_arg', None)
        _o3 = getattr(mod, '_t', None)
        if _o2 is not None:
            mod._command_arg = _cmd_arg
        if _o3 is not None:
            mod._t = lambda k, **kw: k + (f":{kw.get('fields')}" if kw.get('fields') else '')
        _calls = []
        class _Self:
            def _toggle_setting(self, arg, current, **kw):
                _calls.append([arg, current, kw.get('usage'), kw.get('status_line'), kw.get('config_key'), kw.get('label'), kw.get('failed')])
        try:
            getattr(_Self(), '_handle_footer_command')(fx.get('cmd') or '') if hasattr(_Self(), '_handle_footer_command') else getattr(mod.CLICommandsMixin, '_handle_footer_command')(_Self(), fx.get('cmd') or '')
            return _j.dumps(_calls)
        finally:
            if _o1 is not None:
                _cfg.load_config = _o1
            if _o2 is not None:
                mod._command_arg = _o2
            if _o3 is not None:
                mod._t = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
