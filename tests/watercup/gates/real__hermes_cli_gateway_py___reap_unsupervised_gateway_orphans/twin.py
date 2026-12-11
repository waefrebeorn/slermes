'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_reap_unsupervised_gateway_orphans'
    C_FN='cc620_reap_orphans_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._reap_unsupervised_gateway_orphans.__globals__
        _saved=_g.get('supports_systemd_services'); _g['supports_systemd_services']=lambda: bool(fx.get('supervised'))
        try: return str(mod._reap_unsupervised_gateway_orphans())
        finally:
            if _saved is not None: _g['supports_systemd_services']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
