'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='finish'
    C_FN='cc864_finish_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _self=_types.SimpleNamespace(tool_calls_acc={},content_parts=['hello'],reasoning_parts=[],reasoning_details=None,finish_reason='stop',resp_id='id1',resp_model='m1',usage=None)
        _r=mod._ChatStreamAccumulator.finish(_self)
        return str(_r.choices[0].message.content)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
