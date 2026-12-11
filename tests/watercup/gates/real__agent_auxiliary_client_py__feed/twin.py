'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='feed'
    C_FN='cc865_feed_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod._ChatStreamAccumulator.feed.__globals__
        _olds={}
        for _k,_v in [('_notify_aux_timing_response',lambda *a,**k: None),('prompt_progress',lambda c: None)]:
            _olds[_k]=_g.get(_k); _g[_k]=_v
        _self=_types.SimpleNamespace(_prompt_reading=_types.SimpleNamespace(tick=lambda p: False),_check_deadlines=lambda: None,resp_id=None,resp_model=None,usage=None,content_parts=[],finish_reason=None)
        try:
            _r=mod._ChatStreamAccumulator.feed(_self,_types.SimpleNamespace(id='i1',model='m1',usage=None,choices=[]))
            return str(_r)
        finally:
            for _k in _olds: _g[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
