'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/billing_view.py'
    PY_FN='validate_charge_amount'
    C_FN='cc1625_validate_charge_amount_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, warnings as _w
        _w.filterwarnings('ignore')
        _self=_types.SimpleNamespace()
        try:
            _r=mod.validate_charge_amount('bash -c "echo hi"', min_usd=None, max_usd=None)
            return str(_r)
        except BaseException as _e:
            return 'ERROR:'+type(_e).__name__

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
