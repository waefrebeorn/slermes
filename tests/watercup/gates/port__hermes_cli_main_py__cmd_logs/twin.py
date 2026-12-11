'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='cmd_logs'
    C_FN='cc632_cmd_logs_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _fake=_types.ModuleType('hermes_cli.logs')
        _called=[]
        _fake.list_logs=lambda: _called.append('list')
        _fake.tail_log=lambda *a,**k: _called.append('tail')
        _saved=_sys.modules.get('hermes_cli.logs'); _sys.modules['hermes_cli.logs']=_fake
        try:
            mod.cmd_logs(_types.SimpleNamespace(log_name=str(fx.get('log_name')),lines=50,follow=False,level=None,session=None,since=None,component=None))
            return 'done' if _called==['list'] else 'tail'
        finally:
            if _saved is None: _sys.modules.pop('hermes_cli.logs',None)
            else: _sys.modules['hermes_cli.logs']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
