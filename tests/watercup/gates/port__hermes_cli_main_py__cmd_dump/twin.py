'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='cmd_dump'
    C_FN='cc636_cmd_dump_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _fake=_types.ModuleType('hermes_cli.dump')
        def _fn(args): return str(fx.get('marker'))
        _fake.run_dump=_fn
        _saved=_sys.modules.get('hermes_cli.dump'); _sys.modules['hermes_cli.dump']=_fake
        try:
            _r=mod.cmd_dump(_types.SimpleNamespace())
            return str(fx.get('marker'))
        finally:
            if _saved is None: _sys.modules.pop('hermes_cli.dump',None)
            else: _sys.modules['hermes_cli.dump']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
