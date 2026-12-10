'''twin for batch291:_handle_curator_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_curator_command'
    C_FN = 'cc291_curator_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, json as _j, copy as _copy, io as _io, contextlib as _cl
        _calls = []
        _fake = _types.ModuleType('hermes_cli.curator')
        def _cli_main(tokens):
            _calls.append(['cli_main', list(tokens)])
            if fx.get('raises') == 'SystemExit':
                raise SystemExit(0)
            if fx.get('raises') == 'RuntimeError':
                raise RuntimeError('boom')
        _fake.cli_main = _cli_main
        _saved = _sys.modules.get('hermes_cli.curator')
        _sys.modules['hermes_cli.curator'] = _fake
        _o = getattr(mod, '_t', None)
        if _o is not None:
            mod._t = lambda k, **kw: k + ('|error=' + str(kw.get('error')) if kw.get('error') is not None else '')
        _tokens = _copy.deepcopy(fx.get('tokens') or [])
        _cmd = '/curator' + ((' ' + ' '.join(_tokens)) if _tokens else '')
        _buf = _io.StringIO()
        try:
            with _cl.redirect_stdout(_buf):
                getattr(mod.CLICommandsMixin, '_handle_curator_command')(object(), _cmd if _cmd != '/curator' or _tokens else '')
            _out = _buf.getvalue()
            if _out:
                _calls.append(['print', _out[:-1] if _out.endswith('\n') else _out])
            return _j.dumps(_calls)
        finally:
            if _saved is None:
                _sys.modules.pop('hermes_cli.curator', None)
            else:
                _sys.modules['hermes_cli.curator'] = _saved
            if _o is not None:
                mod._t = _o

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
