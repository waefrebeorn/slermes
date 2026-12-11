'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='prefers_fresh_final_streaming'
    C_FN='cc725_prefers_fresh_final_streaming_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _self=_types.SimpleNamespace(_platform_by_chat={},descriptor=_types.SimpleNamespace(platform='telegram'),_slack_unfurl_hints=lambda platform: {})
        return str(mod.RelayAdapter.prefers_fresh_final_streaming(_self,'hello'))

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
