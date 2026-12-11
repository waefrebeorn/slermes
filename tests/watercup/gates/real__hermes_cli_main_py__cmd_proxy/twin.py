'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='cmd_proxy'
    C_FN='cc652_cmd_proxy_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _pkg=_types.ModuleType('hermes_cli.proxy'); _fake=_types.ModuleType('hermes_cli.proxy.cli')
        _fake.cmd_proxy=lambda args: int(fx.get('rc') or 0)
        _sp=_sys.modules.get('hermes_cli.proxy'); _sf=_sys.modules.get('hermes_cli.proxy.cli')
        _sys.modules['hermes_cli.proxy']=_pkg; _sys.modules['hermes_cli.proxy.cli']=_fake
        try:
            mod.cmd_proxy(_types.SimpleNamespace())
            return 'done'
        except SystemExit as _e:
            return f'exit:{_e.code}'
        finally:
            if _sp is None: _sys.modules.pop('hermes_cli.proxy',None)
            else: _sys.modules['hermes_cli.proxy']=_sp
            if _sf is None: _sys.modules.pop('hermes_cli.proxy.cli',None)
            else: _sys.modules['hermes_cli.proxy.cli']=_sf

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
