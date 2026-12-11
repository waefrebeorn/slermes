'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='prompt_linux_gateway_install_scope'
    C_FN='cc629_prompt_install_scope_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        try:
            _r=mod.prompt_linux_gateway_install_scope()
            return str(_r) if _r is not None else 'None'
        except Exception as _e:
            return f'raised:{type(_e).__name__}'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
