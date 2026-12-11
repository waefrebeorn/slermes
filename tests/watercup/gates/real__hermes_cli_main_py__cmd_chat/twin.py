'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='cmd_chat'
    C_FN='cc652_cmd_chat_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _f1=_types.ModuleType('hermes_cli.stream_json'); _f1.stream_json_requested=lambda args: True
        _f2=_types.ModuleType('hermes_cli.gateway_chat_startup'); _f2.launch_gateway_chat=lambda args: int(fx.get('code') or 0)
        _s1=_sys.modules.get('hermes_cli.stream_json'); _s2=_sys.modules.get('hermes_cli.gateway_chat_startup')
        _sys.modules['hermes_cli.stream_json']=_f1; _sys.modules['hermes_cli.gateway_chat_startup']=_f2
        try:
            mod.cmd_chat(_types.SimpleNamespace())
            return 'done'
        except SystemExit as _e:
            return f'exit:{_e.code}'
        finally:
            if _s1 is None: _sys.modules.pop('hermes_cli.stream_json',None)
            else: _sys.modules['hermes_cli.stream_json']=_s1
            if _s2 is None: _sys.modules.pop('hermes_cli.gateway_chat_startup',None)
            else: _sys.modules['hermes_cli.gateway_chat_startup']=_s2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
