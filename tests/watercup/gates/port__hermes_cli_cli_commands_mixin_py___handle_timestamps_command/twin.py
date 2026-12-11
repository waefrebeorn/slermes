'''twin for batch387:_handle_timestamps_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_timestamps_command'
    C_FN = 'cc387_timestamps_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _captured = {}
        _o1 = getattr(mod, '_command_arg', None)
        _o2 = getattr(mod, '_toggle_target', None)
        _o3 = getattr(mod, '_t', None)
        _o4 = getattr(mod.CLICommandsMixin, '_toggle_setting', None)
        if _o1 is not None:
            mod._command_arg = lambda cmd, lower=True: fx.get('arg') or ''
        if _o2 is not None:
            def _tt(arg, current):
                _v = fx.get('target')
                return {'True': True, 'False': False}.get(_v, _v)
            mod._toggle_target = _tt
        if _o3 is not None:
            mod._t = lambda key, **kw: fx.get('usage') if key == 'timestamps.usage' else fx.get('label') if key == 'timestamps.label' else key
        if _o4 is not None:
            def _ts(self, arg, current, **kw):
                _captured.update({'arg': arg, 'current': current, **kw})
            mod.CLICommandsMixin._toggle_setting = _ts
        _self = mod.CLICommandsMixin.__new__(mod.CLICommandsMixin)
        _self.show_timestamps = bool(fx.get('current'))
        try:
            _self._handle_timestamps_command('')
            _cap = dict(_captured)
            _cap['new_state'] = str(_self.show_timestamps) if isinstance(fx.get('target'), str) and fx.get('target') in ('True', 'False') else 'status'
            return _j.dumps(_cap, sort_keys=True)
        finally:
            if _o1 is not None:
                mod._command_arg = _o1
            if _o2 is not None:
                mod._toggle_target = _o2
            if _o3 is not None:
                mod._t = _o3
            if _o4 is not None:
                mod.CLICommandsMixin._toggle_setting = _o4

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
