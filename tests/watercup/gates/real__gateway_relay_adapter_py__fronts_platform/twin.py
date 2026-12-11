'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='fronts_platform'
    C_FN='cc725_fronts_platform_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _ids=[('telegram','x')] if fx.get('found') else []
        _self=_types.SimpleNamespace(_transport=_types.SimpleNamespace(_identities=_ids))
        return str(mod.RelayAdapter.fronts_platform(_self,'telegram'))

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
