'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='install_linux_gateway_from_setup'
    C_FN='cc625_install_from_setup_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod.install_linux_gateway_from_setup.__globals__
        _saved=_g.get('prompt_linux_gateway_install_scope'); _g['prompt_linux_gateway_install_scope']=lambda: fx.get('scope') or None
        try: return str(mod.install_linux_gateway_from_setup())
        finally:
            if _saved is not None: _g['prompt_linux_gateway_install_scope']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
