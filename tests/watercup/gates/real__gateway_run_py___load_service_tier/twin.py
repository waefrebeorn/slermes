'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='GatewayRunner._load_service_tier'
    C_FN='cc1024_load_service_tier_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _old=mod.GatewayRunner.__dict__.get('_cfg_str')
        mod.GatewayRunner._cfg_str=staticmethod(lambda a,b: '')
        try:
            _r=mod.GatewayRunner._load_service_tier()
            return str(_r)
        finally:
            if _old is None:
                try: del mod.GatewayRunner._cfg_str
                except Exception: pass
            else: mod.GatewayRunner._cfg_str=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
