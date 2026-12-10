'''twin for batch296:_handle_btw_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_btw_command'
    C_FN = 'cc296_btw_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, json as _j
        _calls = []
        _fake_gs = _types.ModuleType('hermes_cli.gateway_side')
        _fake_gs.connection_for = lambda s: 'CONN' if fx.get('connection') else None
        def _gstart(conn, sid, kind, prompt):
            _calls.append(['gateway_start', sid, kind, prompt])
            return ('tid', 'WAIT')
        _fake_gs.start = _gstart
        _saved_gs = _sys.modules.get('hermes_cli.gateway_side')
        _sys.modules['hermes_cli.gateway_side'] = _fake_gs
        def _tk(k, **kw):
            if kw:
                return k + '|' + ','.join(f"{a}={b}" for a, b in kw.items())
            return k
        _o = {}
        for _nm, _fn in [('_command_arg', lambda cmd: fx.get('question') or ''), ('_lines', lambda s: [s]), ('_ellipsize', lambda s, n: fx.get('ellipsized') or ''), ('_t', _tk), ('_gt', _tk)]:
            _o[_nm] = getattr(mod, _nm, None)
            setattr(mod, _nm, _fn)
        _o['_cp'] = getattr(mod, '_cp', None)
        if _o['_cp'] is not None:
            mod._cp = lambda *a: _calls.append(['cp'] + list(a))
        class _Self(mod.CLICommandsMixin):
            def _side_worker(self, wait, name=None, fail_label=None, header_lines=None, title_suffix=None, empty_note=None):
                _calls.append(['side_worker', wait, name, fail_label, list(header_lines or []), title_suffix, empty_note])
                return _types.SimpleNamespace(start=lambda: _calls.append(['start']))
        _self = _Self.__new__(_Self)
        _self.session_id = fx.get('session_id') or ''
        try:
            getattr(mod.CLICommandsMixin, '_handle_btw_command')(_self, fx.get('cmd') or '')
            return _j.dumps(_calls)
        finally:
            if _saved_gs is None:
                _sys.modules.pop('hermes_cli.gateway_side', None)
            else:
                _sys.modules['hermes_cli.gateway_side'] = _saved_gs
            for _nm in ('_command_arg', '_lines', '_ellipsize', '_t', '_gt', '_cp'):
                if _o.get(_nm) is not None:
                    setattr(mod, _nm, _o[_nm])

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
