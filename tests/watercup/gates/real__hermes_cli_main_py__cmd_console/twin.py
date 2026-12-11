'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='cmd_console'
    C_FN='cc649_cmd_console_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _fake=_types.ModuleType('hermes_cli.console_engine')
        _fake.run_console_repl=lambda: str(fx.get('marker'))
        _saved=_sys.modules.get('hermes_cli.console_engine'); _sys.modules['hermes_cli.console_engine']=_fake
        try: return str(mod.cmd_console(_types.SimpleNamespace()))
        finally:
            if _saved is None: _sys.modules.pop('hermes_cli.console_engine',None)
            else: _sys.modules['hermes_cli.console_engine']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
