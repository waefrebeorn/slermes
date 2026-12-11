'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter.set_status_text'
    C_FN='cc658_set_status_text_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, json as _json
        _self=_types.SimpleNamespace()
        mod.BasePlatformAdapter.set_status_text(_self,str(fx.get('chat')),str(fx.get('text')))
        return _json.dumps(_self._status_text,sort_keys=True)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
