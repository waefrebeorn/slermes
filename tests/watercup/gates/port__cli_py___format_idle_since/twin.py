'''twin for batch435:_format_idle_since.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_status_bar_mixin.py'
    PY_FN = '_format_idle_since'
    C_FN = 'cc435_format_idle_since_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import cli as _cli_mod
        _o1 = getattr(_cli_mod, 'format_duration_compact', None)
        if _o1 is not None:
            _cli_mod.format_duration_compact = lambda v: fx.get('dur') or ''
        _o_time = getattr(mod, 'time', None)
        import types as _types
        _fake_time = _types.SimpleNamespace(time=lambda: fx.get('now') or 0.0)
        _saved_time = getattr(mod, 'time', None)
        try:
            mod.time = _fake_time
        except Exception:
            pass
        try:
            _last = fx.get('last_finished_at') if fx.get('has_last') else None
            return mod.CLIStatusBarMixin._format_idle_since(_last, bool(fx.get('turn_live')))
        finally:
            if _o1 is not None:
                _cli_mod.format_duration_compact = _o1
            try:
                mod.time = _saved_time
            except Exception:
                pass

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
