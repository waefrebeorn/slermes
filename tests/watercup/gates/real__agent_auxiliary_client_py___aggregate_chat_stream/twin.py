'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='_aggregate_chat_stream'
    C_FN='cc855_aggregate_chat_stream_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _key='agent.auxiliary_stream_watchdog'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.__dict__.update(_old.__dict__ if _old is not None else {})
        _fake.consume_chat_stream=lambda chunks,acc,no_progress: None
        _fake._close_chunk_stream=lambda chunks: None
        _sys.modules[_key]=_fake
        import agent as _agentpkg; _oldattr=getattr(_agentpkg,'auxiliary_stream_watchdog',None); _agentpkg.auxiliary_stream_watchdog=_fake
        _g=mod._aggregate_chat_stream.__globals__
        class _FakeAcc:
            def __init__(self,**k): pass
            def finish(self): return 'resp1'
        _oldacc=_g.get('_ChatStreamAccumulator'); _g['_ChatStreamAccumulator']=_FakeAcc
        try:
            _r=mod._aggregate_chat_stream([])
            return str(_r)
        finally:
            _g['_ChatStreamAccumulator']=_oldacc
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old
            _agentpkg.auxiliary_stream_watchdog=_oldattr

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
