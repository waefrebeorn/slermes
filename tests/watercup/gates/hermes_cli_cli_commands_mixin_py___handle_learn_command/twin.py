'''twin for batch293:_handle_learn_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_learn_command'
    C_FN = 'cc293_learn_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, json as _j, io as _io, contextlib as _cl, queue as _queue
        _calls = []
        _fake_cli = _types.ModuleType('cli')
        _fake_cli._cli_visible_print = lambda s: _calls.append(['visible_print', s])
        _saved_cli = _sys.modules.get('cli')
        _sys.modules['cli'] = _fake_cli
        _pkg = _types.ModuleType('agent')
        _sub = _types.ModuleType('agent.learn_prompt')
        setattr(_sub, 'build_learn_prompt', lambda req: fx.get('built') or '')
        setattr(_pkg, 'learn_prompt', _sub)
        _saved_pkg = _sys.modules.get('agent')
        _saved_sub = _sys.modules.get('agent.learn_prompt')
        _sys.modules['agent'] = _pkg
        _sys.modules['agent.learn_prompt'] = _sub
        _o = {}
        _o['cmd_arg'] = getattr(mod, '_command_arg', None)
        if _o['cmd_arg'] is not None:
            mod._command_arg = lambda cmd: fx.get('user_request') or ''
        _o['t'] = getattr(mod, '_t', None)
        if _o['t'] is not None:
            mod._t = lambda k, **kw: k + ('|' + ','.join(f"{a}={b}" for a, b in kw.items()) if kw else '')
        _o['ellipsize'] = getattr(mod, '_ellipsize', None)
        if _o['ellipsize'] is not None:
            mod._ellipsize = lambda s, n: fx.get('ellipsized') or ''
        class _Self(mod.CLICommandsMixin):
            pass
        _self = _Self.__new__(_Self)
        if fx.get('has_pending'):
            _self._pending_input = _queue.Queue()
        _buf = _io.StringIO()
        _handler = '_handle_learn_command'
        try:
            with _cl.redirect_stdout(_buf):
                getattr(mod.CLICommandsMixin, _handler)(_self, fx.get('cmd') or '')
            if fx.get('has_pending'):
                _calls.append(['put', _self._pending_input.get_nowait()])
            _out = _buf.getvalue()
            if _out:
                _calls.append(['print', _out[:-1] if _out.endswith('\n') else _out])
            return _j.dumps(_calls)
        finally:
            if _saved_cli is None:
                _sys.modules.pop('cli', None)
            else:
                _sys.modules['cli'] = _saved_cli
            if _saved_pkg is None:
                _sys.modules.pop('agent', None)
            else:
                _sys.modules['agent'] = _saved_pkg
            if _saved_sub is None:
                _sys.modules.pop('agent.learn_prompt', None)
            else:
                _sys.modules['agent.learn_prompt'] = _saved_sub
            if _o.get('cmd_arg') is not None:
                mod._command_arg = _o['cmd_arg']
            if _o.get('t') is not None:
                mod._t = _o['t']
            if _o.get('ellipsize') is not None:
                mod._ellipsize = _o['ellipsize']

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
