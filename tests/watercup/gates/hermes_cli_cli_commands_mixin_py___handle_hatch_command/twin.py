'''twin for batch306:_handle_hatch_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_hatch_command'
    C_FN = 'cc306_hatch_cmd_empty_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, json as _j, io as _io, contextlib as _cl
        _calls = []
        _saved = {}
        for _nm in ('agent.pet', 'agent.pet.store', 'agent.pet.generate', 'agent.pet.generate.imagegen', 'hermes_cli.pets'):
            _saved[_nm] = _sys.modules.get(_nm)
        _pet_pkg = _types.ModuleType('agent.pet')
        _pet_pkg.store = _types.ModuleType('agent.pet.store')
        _sys.modules['agent.pet'] = _pet_pkg
        _sys.modules['agent.pet.store'] = _pet_pkg.store
        _gen = _types.ModuleType('agent.pet.generate')
        _gen.orchestrate = lambda *a, **kw: None
        _sys.modules['agent.pet.generate'] = _gen
        _img = _types.ModuleType('agent.pet.generate.imagegen')
        class _GenerationError(Exception):
            pass
        _img.GenerationError = _GenerationError
        _sys.modules['agent.pet.generate.imagegen'] = _img
        _pets = _types.ModuleType('hermes_cli.pets')
        _pets._set_active = lambda *a: None
        _sys.modules['hermes_cli.pets'] = _pets
        _o = {}
        _o['cmd_arg'] = getattr(mod, '_command_arg', None)
        if _o['cmd_arg'] is not None:
            mod._command_arg = lambda cmd: ''
        _o['t'] = getattr(mod, '_t', None)
        if _o['t'] is not None:
            mod._t = lambda k, **kw: k
        class _Self(mod.CLICommandsMixin):
            def _prompt_text_input(self, prompt):
                _calls.append(['prompt', prompt])
                if fx.get('raises_eof'):
                    raise EOFError
                return fx.get('typed')
        _buf = _io.StringIO()
        try:
            with _cl.redirect_stdout(_buf):
                getattr(mod.CLICommandsMixin, '_handle_hatch_command')(_Self.__new__(_Self), fx.get('cmd') or '')
            _out = _buf.getvalue()
            _calls.append(['print', _out[:-1] if _out.endswith('\n') else _out])
            return _j.dumps(_calls)
        finally:
            for _nm, _v in _saved.items():
                if _v is None:
                    _sys.modules.pop(_nm, None)
                else:
                    _sys.modules[_nm] = _v
            _sys.modules.pop('agent.pet', None)
            if _o.get('cmd_arg') is not None:
                mod._command_arg = _o['cmd_arg']
            if _o.get('t') is not None:
                mod._t = _o['t']

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
