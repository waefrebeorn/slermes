'''twin for batch287:_handle_indicator_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_indicator_command'
    C_FN = 'cc287_indicator_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        def _t(k, **kw):
            if kw:
                return k + '|' + ','.join(f"{a}={b}" for a, b in kw.items())
            return k
        _o = {}
        for _nm, _fn in [('_command_arg', None), ('_t', _t), ('_dim_line', lambda s: f"DIM({s})"), ('_accent_line', lambda s: f"ACC({s})")]:
            _o[_nm] = getattr(mod, _nm, None)
            if _o[_nm] is not None or _nm == '_t':
                setattr(mod, _nm, _fn if _fn is not None else (lambda cmd, lower=False: ((cmd or '').strip().split()[1] if len((cmd or '').strip().split()) > 1 else '').lower() if lower else ((cmd or '').strip().split()[1] if len((cmd or '').strip().split()) > 1 else '')))
        _calls = []
        def _cp(*a):
            _calls.append(['cp'] + list(a))
        _o['_cp'] = getattr(mod, '_cp', None)
        if _o['_cp'] is not None:
            mod._cp = _cp
        import copy as _copy, json as _j
        _o['_persist_display_choice'] = getattr(mod, '_persist_display_choice', None)
        if _o['_persist_display_choice'] is not None:
            mod._persist_display_choice = lambda key, val, *a: _calls.append(['persist_display_choice', key, val] + list(a))
        class _Self:
            def __init__(self):
                self.config = {'display': _copy.deepcopy(fx.get('cfg_display') or {})}
        _self = _Self()
        try:
            getattr(mod.CLICommandsMixin, '_handle_indicator_command')(_self, fx.get('cmd') or '')
            _cfg_out = _self.config
            return f"{_j.dumps(_cfg_out)}|{_j.dumps(_calls)}"
        finally:
            for _nm in ('_command_arg', '_t', '_dim_line', '_accent_line', '_cp'):
                if _o.get(_nm) is not None:
                    setattr(mod, _nm, _o[_nm])
            if _o.get('_persist_display_choice') is not None:
                mod._persist_display_choice = _o['_persist_display_choice']

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
