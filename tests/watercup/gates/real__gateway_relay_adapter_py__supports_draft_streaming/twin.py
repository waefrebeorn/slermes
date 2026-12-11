'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='supports_draft_streaming'
    C_FN='cc738_supports_draft_streaming_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _desc=_types.SimpleNamespace(supports_draft_streaming=False,supported_ops=(),platform='x')
        _r=mod.RelayAdapter.supports_draft_streaming(_types.SimpleNamespace(descriptor=_desc))
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
