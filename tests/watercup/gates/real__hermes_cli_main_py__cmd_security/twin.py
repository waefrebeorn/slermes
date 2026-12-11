'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='cmd_security'
    C_FN='cc652_cmd_security_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        try:
            mod.cmd_security(_types.SimpleNamespace(security_command='bogus'))
            return 'done'
        except SystemExit as _e:
            return f'exit:{_e.code}'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
