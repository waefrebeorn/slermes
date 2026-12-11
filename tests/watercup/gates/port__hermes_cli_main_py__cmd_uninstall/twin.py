'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='cmd_uninstall'
    C_FN='cc639_cmd_uninstall_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, io as _io, contextlib as _ctx
        _fake=_types.ModuleType('hermes_cli.gui_uninstall')
        _fake.gui_install_summary=lambda: {'k': 1}
        _saved=_sys.modules.get('hermes_cli.gui_uninstall'); _sys.modules['hermes_cli.gui_uninstall']=_fake
        try:
            _buf=_io.StringIO()
            with _ctx.redirect_stdout(_buf):
                mod.cmd_uninstall(_types.SimpleNamespace(gui_summary=bool(fx.get('gui'))))
            return _buf.getvalue().strip() or 'done'
        finally:
            if _saved is None: _sys.modules.pop('hermes_cli.gui_uninstall',None)
            else: _sys.modules['hermes_cli.gui_uninstall']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
