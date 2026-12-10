'''twin for batch289:_handle_focus_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_focus_command'
    C_FN = 'cc289_focus_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, json as _j
        import hermes_cli.focus_view as _fv
        _calls = []
        _o = {}
        _vals = {
            'resolve_focus_arg': lambda arg, cur: (fx.get('action') or '', bool(fx.get('target'))),
            'normalize_tool_progress_mode': lambda m: fx.get('restore_mode') or '',
            'format_focus_status': lambda cur, rm: fx.get('status_text') or '',
            'format_focus_toggle_message': lambda cur, rm: fx.get('toggle_message') or '',
            'FOCUS_TOOL_PROGRESS_MODE': fx.get('focus_mode_const') or '',
            'FOCUS_CONFIG_KEY': fx.get('config_key') or '',
        }
        for _nm, _v in _vals.items():
            _o[_nm] = getattr(_fv, _nm, None)
            setattr(_fv, _nm, _v)
        _fake_colors = _types.ModuleType('hermes_cli.colors')
        class _Colors:
            GREEN = '<GREEN>'
            DIM = '<DIM>'
            BOLD = '<BOLD>'
            RESET = '<RESET>'
        _fake_colors.Colors = _Colors
        _saved_colors = _sys.modules.get('hermes_cli.colors')
        _sys.modules['hermes_cli.colors'] = _fake_colors
        def _cmd_arg(cmd, lower=False):
            parts = (cmd or '').strip().split()
            a = parts[1] if len(parts) > 1 else ''
            return a.lower() if lower else a
        _o['cmd_arg'] = getattr(mod, '_command_arg', None)
        if _o['cmd_arg'] is not None:
            mod._command_arg = _cmd_arg
        _o['cp'] = getattr(mod, '_cp', None)
        if _o['cp'] is not None:
            mod._cp = lambda *a: _calls.append(['cp'] + list(a))
        _o['save'] = getattr(mod, '_save', None)
        if _o['save'] is not None:
            mod._save = lambda k, v: _calls.append(['save', k, v])
        class _Self:
            def __init__(self):
                self._focus_view_enabled = bool(fx.get('enabled'))
                self._focus_saved_tool_progress = fx.get('saved_mode')
                self.tool_progress_mode = fx.get('live_mode') or ''
                self._focus_hidden_lines = 7
            def _set_tool_progress_mode(self, mode):
                _calls.append(['set_mode', mode])
        _self = _Self()
        try:
            getattr(mod.CLICommandsMixin, '_handle_focus_command')(_self, fx.get('cmd') or '')
            _enabled = _self._focus_view_enabled
            _saved = _self._focus_saved_tool_progress if _self._focus_saved_tool_progress is not None else 'None'
            return f"{_enabled}|{_saved}|{_j.dumps(_calls)}"
        finally:
            for _nm, _v in _vals.items():
                if _o.get(_nm) is not None:
                    setattr(_fv, _nm, _o[_nm])
            if _saved_colors is None:
                _sys.modules.pop('hermes_cli.colors', None)
            else:
                _sys.modules['hermes_cli.colors'] = _saved_colors
            if _o.get('cmd_arg') is not None:
                mod._command_arg = _o['cmd_arg']
            if _o.get('cp') is not None:
                mod._cp = _o['cp']
            if _o.get('save') is not None:
                mod._save = _o['save']

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
