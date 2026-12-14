'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main_agent_cmds.py'
    PY_FN='cmd_monitoring'
    C_FN='cc633_cmd_monitoring_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, io as _io, contextlib as _ctx
        _fake=_types.ModuleType('hermes_cli.config')
        _fake.load_config=lambda: {}
        _saved=_sys.modules.get('hermes_cli.config'); _sys.modules['hermes_cli.config']=_fake
        try:
            with _ctx.redirect_stdout(_io.StringIO()):
                mod.cmd_monitoring(_types.SimpleNamespace(monitoring_action=None))
            return 'done'
        finally:
            if _saved is None: _sys.modules.pop('hermes_cli.config',None)
            else: _sys.modules['hermes_cli.config']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
