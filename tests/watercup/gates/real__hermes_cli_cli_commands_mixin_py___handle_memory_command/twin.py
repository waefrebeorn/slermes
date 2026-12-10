'''twin for batch292:_handle_memory_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_handle_memory_command'
    C_FN = 'cc292_memory_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, json as _j, io as _io, contextlib as _cl
        _calls = []
        _fake_wa_mod = _types.ModuleType('approval.write_approval')
        _fake_wa_mod.SKILLS = 'SKILLS'
        _fake_wa_mod.MEMORY = 'MEMORY'
        _approval_pkg = _types.ModuleType('approval')
        _approval_pkg.write_approval = _fake_wa_mod
        _saved_approval = _sys.modules.get('approval')
        _saved_wa = _sys.modules.get('approval.write_approval')
        _sys.modules['approval'] = _approval_pkg
        _sys.modules['approval.write_approval'] = _fake_wa_mod
        _fake_wac = _types.ModuleType('hermes_cli.write_approval_commands')
        def _handle_pending(subsys, args, memory_store='UNSET', set_mode_fn=None):
            if memory_store == 'UNSET':
                _calls.append(['handle_pending', subsys, list(args)])
            else:
                _calls.append(['handle_pending', subsys, list(args), 'STORE'])
            if set_mode_fn is not None:
                set_mode_fn(True)
            return fx.get('out')
        _fake_wac.handle_pending_subcommand = _handle_pending
        _saved_wac = _sys.modules.get('hermes_cli.write_approval_commands')
        _sys.modules['hermes_cli.write_approval_commands'] = _fake_wac
        _fake_mt = _types.ModuleType('tools.memory_tool')
        def _load_store():
            _calls.append(['load_on_disk_store'])
            return 'STORE'
        _fake_mt.load_on_disk_store = _load_store
        _saved_mt = _sys.modules.get('tools.memory_tool')
        _sys.modules['tools.memory_tool'] = _fake_mt
        _o_t = getattr(mod, '_t', None)
        if _o_t is not None:
            mod._t = lambda k, **kw: k
        class _Self:
            def __init__(self):
                self.agent = _types.SimpleNamespace(_memory_store='STORE' if fx.get('store_present') else None)
            def _save_write_approval(self, subsystem, enabled):
                _calls.append(['save_write_approval', subsystem, enabled])
        _buf = _io.StringIO()
        try:
            with _cl.redirect_stdout(_buf):
                getattr(mod.CLICommandsMixin, '_handle_memory_command')(_Self(), fx.get('cmd') or '')
            _out = _buf.getvalue()
            if _out:
                _calls.append(['print', _out[:-1] if _out.endswith('\n') else _out])
            return _j.dumps(_calls)
        finally:
            if _saved_mt is None:
                _sys.modules.pop('tools.memory_tool', None)
            else:
                _sys.modules['tools.memory_tool'] = _saved_mt
            if _o_t is not None:
                mod._t = _o_t
            if _saved_approval is None:
                _sys.modules.pop('approval', None)
            else:
                _sys.modules['approval'] = _saved_approval
            if _saved_wa is None:
                _sys.modules.pop('approval.write_approval', None)
            else:
                _sys.modules['approval.write_approval'] = _saved_wa
            if _saved_wac is None:
                _sys.modules.pop('hermes_cli.write_approval_commands', None)
            else:
                _sys.modules['hermes_cli.write_approval_commands'] = _saved_wac

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
