'''twin for batch297:_handle_export_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_export_command'
    C_FN = 'cc297_export_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, json as _j, io as _io, contextlib as _cl, copy as _copy
        _calls = []
        def _tk(k, **kw):
            if kw:
                return k + '|' + ','.join(f"{a}={b}" for a, b in kw.items())
            return k
        _o = {}
        _o['t'] = getattr(mod, '_t', None)
        if _o['t'] is not None:
            mod._t = _tk
        _o['pr'] = getattr(mod, '_pr', None)
        if _o['pr'] is not None:
            mod._pr = lambda *a: _calls.append(['pr'] + list(a))
        _o['take_flag'] = getattr(mod, '_take_flag', None)
        if _o['take_flag'] is not None:
            mod._take_flag = lambda parts, flag: (_copy.deepcopy(fx.get('parts') or []), fx.get('output'), bool(fx.get('ok')))
        _fake = _types.ModuleType('hermes_cli.profiles')
        def _export(name, out):
            _calls.append(['export_profile', name, out])
            if fx.get('raises'):
                raise ValueError('boom')
            return fx.get('result') or ''
        _fake.export_profile = _export
        _fake.get_active_profile_name = lambda: fx.get('active')
        _fake.get_profile_export_path = lambda name: fx.get('export_path') or ''
        _saved = _sys.modules.get('hermes_cli.profiles')
        _sys.modules['hermes_cli.profiles'] = _fake
        _buf = _io.StringIO()
        try:
            with _cl.redirect_stdout(_buf):
                getattr(mod.CLICommandsMixin, '_handle_export_command')(object(), fx.get('cmd') or '')
            _out = _buf.getvalue()
            if _out:
                _calls.append(['print', _out[:-1] if _out.endswith('\n') else _out])
            return _j.dumps(_calls)
        finally:
            if _saved is None:
                _sys.modules.pop('hermes_cli.profiles', None)
            else:
                _sys.modules['hermes_cli.profiles'] = _saved
            for _nm in ('t', 'pr', 'take_flag'):
                if _o.get(_nm) is not None:
                    setattr(mod, '_' + _nm, _o[_nm])

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
