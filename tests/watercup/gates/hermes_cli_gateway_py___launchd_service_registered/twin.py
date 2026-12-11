'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_launchd_service_registered'
    C_FN='cc600_launchd_registered_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod._launchd_service_registered.__globals__
        _o1=_g.get('subprocess')
        _fake=_types.SimpleNamespace(run=lambda cmd,timeout=None,**kw: _types.SimpleNamespace(returncode=int(fx.get('rc') or 0)))
        if _o1 is not None: _g['subprocess']=_fake
        try: return str(mod._launchd_service_registered('ai.hermes.gateway'))
        finally:
            if _o1 is not None: _g['subprocess']=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
