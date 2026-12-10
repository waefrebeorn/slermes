'''twin for batch291:_handle_kanban_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_kanban_command'
    C_FN = 'cc291_kanban_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, json as _j, io as _io, contextlib as _cl
        _calls = []
        _fake = _types.ModuleType('hermes_cli.kanban')
        def _run_slash(rest):
            _calls.append(['run_slash', rest])
            if fx.get('raises'):
                raise RuntimeError('boom')
            return fx.get('output')
        _fake.run_slash = _run_slash
        _saved = _sys.modules.get('hermes_cli.kanban')
        _sys.modules['hermes_cli.kanban'] = _fake
        _o = getattr(mod, '_t', None)
        if _o is not None:
            mod._t = lambda k, **kw: k + ('|error=' + str(kw.get('error')) if kw.get('error') is not None else '')
        _buf = _io.StringIO()
        try:
            with _cl.redirect_stdout(_buf):
                getattr(mod.CLICommandsMixin, '_handle_kanban_command')(object(), fx.get('cmd') or '')
            _out = _buf.getvalue()
            if _out:
                _calls.append(['print', _out[:-1] if _out.endswith('\n') else _out])
            return _j.dumps(_calls)
        finally:
            if _saved is None:
                _sys.modules.pop('hermes_cli.kanban', None)
            else:
                _sys.modules['hermes_cli.kanban'] = _saved
            if _o is not None:
                mod._t = _o

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
