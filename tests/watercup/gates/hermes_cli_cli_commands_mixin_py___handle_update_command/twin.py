'''twin for batch305:_handle_update_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_update_command'
    C_FN = 'cc305_update_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, io as _io, contextlib as _cl
        _fake = _types.ModuleType('hermes_cli.config')
        _fake.is_managed = lambda: bool(fx.get('managed'))
        _fake.format_managed_message = lambda s: fx.get('managed_msg') or ''
        _saved = _sys.modules.get('hermes_cli.config')
        _sys.modules['hermes_cli.config'] = _fake
        _o = {}
        _o['t'] = getattr(mod, '_t', None)
        if _o['t'] is not None:
            mod._t = lambda k, **kw: k
        _buf = _io.StringIO()
        try:
            with _cl.redirect_stdout(_buf):
                _r = getattr(mod.CLICommandsMixin, '_handle_update_command')(object())
            _out = _buf.getvalue()
            if _out.endswith('\n'):
                _out = _out[:-1]
            return f"{_r}|{_out}"
        finally:
            if _saved is None:
                _sys.modules.pop('hermes_cli.config', None)
            else:
                _sys.modules['hermes_cli.config'] = _saved
            if _o.get('t') is not None:
                mod._t = _o['t']

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
