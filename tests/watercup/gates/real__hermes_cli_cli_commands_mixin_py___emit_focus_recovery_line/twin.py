'''twin for batch285:_emit_focus_recovery_line.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_emit_focus_recovery_line'
    C_FN = 'cc285_emit_focus_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        Base = getattr(mod, 'CLICommandsMixin', None) or type('Base', (), {})
        class _Self(Base):
            def __init__(self):
                self._focus_hidden_lines = int(fx.get('count') or 0)
                self._focus_last_counted_tool = 'tool1'
                self._focus_view_enabled = bool(fx.get('view_enabled'))
        import hermes_cli.focus_view as _fv
        _o1 = getattr(_fv, 'format_hidden_line', None)
        if _o1 is not None:
            _fv.format_hidden_line = lambda count: fx.get('line') or ''
        _calls = []
        def _cp(s):
            if fx.get('print_raises'):
                raise RuntimeError('boom')
            _calls.append(['cp', s])
        _o2 = getattr(mod, '_cp', None)
        _o3 = getattr(mod, '_dim_line', None)
        if _o2 is not None:
            mod._cp = _cp
        if _o3 is not None:
            mod._dim_line = lambda s: f"DIM({s})"
        _self = _Self()
        try:
            fn = getattr(_self, '_emit_focus_recovery_line')
            fn()
            return f"{_self._focus_hidden_lines},{_self._focus_last_counted_tool}|{_j.dumps(_calls)}"
        finally:
            if _o1 is not None:
                _fv.format_hidden_line = _o1
            if _o2 is not None:
                mod._cp = _o2
            if _o3 is not None:
                mod._dim_line = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
