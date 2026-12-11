'''twin for batch387:_note_focus_hidden_line.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_note_focus_hidden_line'
    C_FN = 'cc387_note_focus_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli.focus_view as _fv
        _o1 = getattr(_fv, 'would_display_tool_line', None)
        if _o1 is not None:
            _fv.would_display_tool_line = lambda saved, fn_name, last: bool(fx.get('would'))
        _self = mod.CLICommandsMixin.__new__(mod.CLICommandsMixin)
        _self._focus_view_enabled = bool(fx.get('focus_enabled'))
        _self._focus_saved_tool_progress = fx.get('saved_mode')
        _self._focus_last_counted_tool = fx.get('last')
        _self._focus_hidden_lines = int(fx.get('hidden') or 0)
        try:
            _self._note_focus_hidden_line(fx.get('fn') or '')
            _last = _self._focus_last_counted_tool
            return f"{_self._focus_hidden_lines}|{_last if _last is not None else 'None'}"
        finally:
            if _o1 is not None:
                _fv.would_display_tool_line = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
