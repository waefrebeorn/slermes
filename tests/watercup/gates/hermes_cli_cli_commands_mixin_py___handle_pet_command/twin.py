'''twin for batch302:_handle_pet_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_pet_command'
    C_FN = 'cc302_pet_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, json as _j, io as _io, contextlib as _cl
        _calls = []
        _saved = {}
        for _nm in ('agent.pet.store', 'agent.pet.manifest', 'hermes_cli.pets'):
            _saved[_nm] = _sys.modules.get(_nm)
        _store_pkg = _types.ModuleType('agent.pet')
        _store_pkg.store = _types.ModuleType('agent.pet.store')
        _sys.modules['agent.pet'] = _store_pkg
        _sys.modules['agent.pet.store'] = _store_pkg.store
        _man = _types.ModuleType('agent.pet.manifest')
        class _ManifestError(Exception):
            pass
        _man.ManifestError = _ManifestError
        _sys.modules['agent.pet.manifest'] = _man
        _pets = _types.ModuleType('hermes_cli.pets')
        def _toggle():
            _calls.append(['toggle_pet_display'])
            return (bool(fx.get('enabled')), fx.get('pet_name') or '', fx.get('err'))
        _pets.toggle_pet_display = _toggle
        _pets._set_active = lambda *a: None
        _pets._set_enabled = lambda *a: None
        _pets.print_pet_gallery = lambda: _calls.append(['print_pet_gallery'])
        _pets.set_pet_scale = lambda v: (0.0, 'err')
        _sys.modules['hermes_cli.pets'] = _pets
        _o = {}
        _o['cmd_arg'] = getattr(mod, '_command_arg', None)
        if _o['cmd_arg'] is not None:
            mod._command_arg = lambda cmd: fx.get('arg') or ''
        _o['t'] = getattr(mod, '_t', None)
        if _o['t'] is not None:
            mod._t = lambda k, **kw: k + ('|' + ','.join(f"{a}={b}" for a, b in kw.items() if b is not None) if kw else '')
        _buf = _io.StringIO()
        try:
            with _cl.redirect_stdout(_buf):
                getattr(mod.CLICommandsMixin, '_handle_pet_command')(object(), fx.get('cmd') or '')
            _out = _buf.getvalue()
            if _out:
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
