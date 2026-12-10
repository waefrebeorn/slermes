'''twin for batch288:_handle_busy_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_busy_command'
    C_FN = 'cc288_busy_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        def _cmd_arg(cmd, lower=False):
            parts = (cmd or '').strip().split()
            a = parts[1] if len(parts) > 1 else ''
            return a.lower() if lower else a
        def _t(k, **kw):
            if kw:
                return k + '|' + ','.join(f"{a}={b}" for a, b in kw.items())
            return k
        _o = {}
        for _nm, _fn in [('_command_arg', _cmd_arg), ('_t', _t), ('_dim_line', lambda s: f"DIM({s})"), ('_accent_line', lambda s: f"ACC({s})")]:
            _o[_nm] = getattr(mod, _nm, None)
            setattr(mod, _nm, _fn)
        _calls = []
        _o['_cp'] = getattr(mod, '_cp', None)
        if _o['_cp'] is not None:
            mod._cp = lambda *a: _calls.append(['cp'] + list(a))
        _o['_persist_display_choice'] = getattr(mod, '_persist_display_choice', None)
        if _o['_persist_display_choice'] is not None:
            mod._persist_display_choice = lambda key, val, *a: _calls.append(['persist_display_choice', key, val] + list(a))
        class _Self:
            def __init__(self):
                self.busy_input_mode = fx.get('busy_mode')
        _self = _Self()
        try:
            getattr(mod.CLICommandsMixin, '_handle_busy_command')(_self, fx.get('cmd') or '')
            _mode = _self.busy_input_mode if _self.busy_input_mode is not None else 'None'
            return f"{_mode}|{_j.dumps(_calls)}"
        finally:
            for _nm in ('_command_arg', '_t', '_dim_line', '_accent_line', '_cp', '_persist_display_choice'):
                if _o.get(_nm) is not None:
                    setattr(mod, _nm, _o[_nm])

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
