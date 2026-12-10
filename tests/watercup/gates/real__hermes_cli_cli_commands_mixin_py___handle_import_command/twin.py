'''twin for batch298:_handle_import_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_import_command'
    C_FN = 'cc298_import_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, json as _j, io as _io, contextlib as _cl, copy as _copy, pathlib as _pl
        _calls = []
        def _tk(k, **kw):
            if kw:
                return k + '|' + ','.join(f"{a}={b}" for a, b in kw.items())
            return k
        _o = {}
        _o['t'] = getattr(mod, '_t', None)
        if _o['t'] is not None:
            mod._t = _tk
        _o['take_flag'] = getattr(mod, '_take_flag', None)
        if _o['take_flag'] is not None:
            mod._take_flag = lambda parts, flag: (_copy.deepcopy(fx.get('parts') or []), fx.get('name'), bool(fx.get('ok')))
        _fake = _types.ModuleType('hermes_cli.profiles')
        def _import_profile(path, name=None):
            _calls.append(['import_profile', path, name])
            if fx.get('raises'):
                raise ValueError('boom')
            return _pl.Path(fx.get('profile_dir') or '')
        _fake.import_profile = _import_profile
        _fake.check_alias_collision = lambda nm: bool(fx.get('collision'))
        def _wrapper(nm):
            _calls.append(['create_wrapper', nm])
            return fx.get('wrapper')
        _fake.create_wrapper_script = _wrapper
        _saved = _sys.modules.get('hermes_cli.profiles')
        _sys.modules['hermes_cli.profiles'] = _fake
        _buf = _io.StringIO()
        try:
            with _cl.redirect_stdout(_buf):
                getattr(mod.CLICommandsMixin, '_handle_import_command')(object(), fx.get('cmd') or '')
            _out = _buf.getvalue()
            if _out:
                _calls.append(['print', _out[:-1] if _out.endswith('\n') else _out])
            return _j.dumps(_calls)
        finally:
            if _saved is None:
                _sys.modules.pop('hermes_cli.profiles', None)
            else:
                _sys.modules['hermes_cli.profiles'] = _saved
            if _o.get('t') is not None:
                mod._t = _o['t']
            if _o.get('take_flag') is not None:
                mod._take_flag = _o['take_flag']

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
