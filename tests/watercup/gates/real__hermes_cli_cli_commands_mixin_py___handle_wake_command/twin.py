'''twin for batch304:_handle_wake_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_wake_command'
    C_FN = 'cc304_wake_cmd_json'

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
        _o['cp'] = getattr(mod, '_cp', None)
        if _o['cp'] is not None:
            mod._cp = lambda *a: _calls.append(['cp'] + list(a))
        _o['cmd_arg'] = getattr(mod, '_command_arg', None)
        if _o['cmd_arg'] is not None:
            mod._command_arg = lambda cmd, lower=False: (fx.get('arg') or '').lower() if lower else (fx.get('arg') or '')
        class _Self(mod.CLICommandsMixin):
            def _start_wake_word_listener(self, announce=False):
                _calls.append(['start_listener', announce])
                return bool(fx.get('start_ok'))
            def _stop_wake_word_listener(self, announce=False):
                _calls.append(['stop_listener', announce])
            def _persist_wake_word_enabled(self, enabled):
                _calls.append(['persist_enabled', enabled])
        _self = _Self.__new__(_Self)
        _self._wake_word_active = bool(fx.get('wake_active'))
        try:
            getattr(mod.CLICommandsMixin, '_handle_wake_command')(_self, fx.get('cmd') or '')
            return _j.dumps(_calls)
        finally:
            if _o.get('t') is not None:
                mod._t = _o['t']
            if _o.get('cp') is not None:
                mod._cp = _o['cp']
            if _o.get('cmd_arg') is not None:
                mod._command_arg = _o['cmd_arg']

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
