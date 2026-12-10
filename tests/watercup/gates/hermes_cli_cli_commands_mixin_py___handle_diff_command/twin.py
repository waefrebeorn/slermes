'''twin for batch297:_handle_diff_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_diff_command'
    C_FN = 'cc297_diff_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, json as _j, io as _io, contextlib as _cl, copy as _copy, os as _os
        _calls = []
        def _tk(k, **kw):
            if kw:
                return k + '|' + ','.join(f"{a}={b}" for a, b in kw.items())
            return k
        _o = {}
        _o['t'] = getattr(mod, '_t', None)
        if _o['t'] is not None:
            mod._t = _tk
        _o['gt'] = getattr(mod, '_gt', None)
        if _o['gt'] is not None:
            mod._gt = _tk
        _o['pr'] = getattr(mod, '_pr', None)
        if _o['pr'] is not None:
            mod._pr = lambda *a: _calls.append(['pr'] + list(a))
        _o['shlex_args'] = getattr(mod, '_shlex_args', None)
        if _o['shlex_args'] is not None:
            mod._shlex_args = lambda cmd: _copy.deepcopy(fx.get('tokens') or [])
        _fake = _types.ModuleType('hermes_cli.working_diff')
        def _collect(cwd, mode=None, paths=None):
            _calls.append(['collect', cwd, mode, paths])
            return _copy.deepcopy(fx.get('result') or {})
        _fake.collect_working_diff = _collect
        _saved = _sys.modules.get('hermes_cli.working_diff')
        _sys.modules['hermes_cli.working_diff'] = _fake
        _had_cwd = 'TERMINAL_CWD' in _os.environ
        _old_cwd = _os.environ.get('TERMINAL_CWD')
        _os.environ['TERMINAL_CWD'] = fx.get('cwd') or ''
        class _Self(mod.CLICommandsMixin):
            def _print_diff_text(self, s):
                _calls.append(['print_diff_text', s])
            def _print_diff_body(self, diff, hint, limit=400, total=0):
                _calls.append(['print_diff_body', diff, hint])
            def _print_session_diff(self, cwd, stat_only):
                _calls.append(['session_diff', cwd, stat_only])
        _buf = _io.StringIO()
        try:
            with _cl.redirect_stdout(_buf):
                getattr(mod.CLICommandsMixin, '_handle_diff_command')(_Self.__new__(_Self), fx.get('cmd') or '')
            _out = _buf.getvalue()
            if _out:
                _calls.append(['print', _out[:-1] if _out.endswith('\n') else _out])
            return _j.dumps(_calls)
        finally:
            if _saved is None:
                _sys.modules.pop('hermes_cli.working_diff', None)
            else:
                _sys.modules['hermes_cli.working_diff'] = _saved
            for _nm in ('t', 'gt', 'pr', 'shlex_args'):
                if _o.get(_nm) is not None:
                    setattr(mod, '_' + _nm, _o[_nm])
            if _had_cwd:
                _os.environ['TERMINAL_CWD'] = _old_cwd
            else:
                _os.environ.pop('TERMINAL_CWD', None)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
