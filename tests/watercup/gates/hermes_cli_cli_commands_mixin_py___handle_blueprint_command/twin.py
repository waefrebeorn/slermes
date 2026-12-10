'''twin for batch290:_handle_blueprint_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_blueprint_command'
    C_FN = 'cc290_blueprint_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, json as _j, shlex as _shlex, copy as _copy
        _o = {}
        _o['shlex_args'] = getattr(mod, '_shlex_args', None)
        if _o['shlex_args'] is not None:
            mod._shlex_args = lambda cmd: _copy.deepcopy(fx.get('tokens') or [])
        _o['t'] = getattr(mod, '_t', None)
        if _o['t'] is not None:
            mod._t = lambda k, **kw: k + ('|error=' + str(kw.get('error')) if kw.get('error') is not None else '')
        _fake = _types.ModuleType('hermes_cli.blueprint_cmd')
        def _handler(args):
            if fx.get('raises'):
                raise RuntimeError('boom')
            _calls.append(['handler', args])
            return _types.SimpleNamespace(text=fx.get('output') or '', agent_seed=None)
        setattr(_fake, 'handle_blueprint_command', _handler)
        _saved = _sys.modules.get('hermes_cli.blueprint_cmd')
        _sys.modules['hermes_cli.blueprint_cmd'] = _fake
        _calls = []
        class _Self:
            def _console_print(self, s):
                _calls.append(['console', s])
        try:
            getattr(mod.CLICommandsMixin, '_handle_blueprint_command')(_Self(), fx.get('cmd') or '')
            return _j.dumps(_calls)
        finally:
            if _saved is None:
                _sys.modules.pop('hermes_cli.blueprint_cmd', None)
            else:
                _sys.modules['hermes_cli.blueprint_cmd'] = _saved
            if _o.get('shlex_args') is not None:
                mod._shlex_args = _o['shlex_args']
            if _o.get('t') is not None:
                mod._t = _o['t']

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
