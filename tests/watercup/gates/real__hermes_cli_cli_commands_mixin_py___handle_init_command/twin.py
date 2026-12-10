'''twin for batch294:_handle_init_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_init_command'
    C_FN = 'cc294_init_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, json as _j, io as _io, contextlib as _cl, queue as _queue
        _calls = []
        _fake_cli = _types.ModuleType('cli')
        _fake_cli._cli_visible_print = lambda s: _calls.append(['visible_print', s])
        _saved_cli = _sys.modules.get('cli')
        _sys.modules['cli'] = _fake_cli
        _fake_ic = _types.ModuleType('hermes_cli.init_command')
        def _build(extra=None, session_key=None):
            _calls.append(['build', extra, session_key])
            return fx.get('built') or ''
        _fake_ic.build_init_prompt_for_cwd = _build
        _saved_ic = _sys.modules.get('hermes_cli.init_command')
        _sys.modules['hermes_cli.init_command'] = _fake_ic
        _o = {}
        _o['cmd_arg'] = getattr(mod, '_command_arg', None)
        if _o['cmd_arg'] is not None:
            mod._command_arg = lambda cmd: fx.get('user_text') or ''
        _o['t'] = getattr(mod, '_t', None)
        if _o['t'] is not None:
            mod._t = lambda k, **kw: k
        class _Self(mod.CLICommandsMixin):
            pass
        _self = _Self.__new__(_Self)
        if fx.get('has_pending'):
            _self._pending_input = _queue.Queue()
        _buf = _io.StringIO()
        try:
            with _cl.redirect_stdout(_buf):
                getattr(mod.CLICommandsMixin, '_handle_init_command')(_self, fx.get('cmd') or '')
            if fx.get('has_pending'):
                _calls.append(['put', _self._pending_input.get_nowait()])
            _out = _buf.getvalue()
            if _out:
                _calls.append(['print', _out[:-1] if _out.endswith('\n') else _out])
            _calls = [c for c in _calls if c[0] != 'build']
            return _j.dumps(_calls)
        finally:
            if _saved_cli is None:
                _sys.modules.pop('cli', None)
            else:
                _sys.modules['cli'] = _saved_cli
            if _saved_ic is None:
                _sys.modules.pop('hermes_cli.init_command', None)
            else:
                _sys.modules['hermes_cli.init_command'] = _saved_ic
            if _o.get('cmd_arg') is not None:
                mod._command_arg = _o['cmd_arg']
            if _o.get('t') is not None:
                mod._t = _o['t']

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
