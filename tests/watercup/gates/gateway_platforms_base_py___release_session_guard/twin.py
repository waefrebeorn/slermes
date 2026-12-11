'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter._release_session_guard'
    C_FN='cc538_release_guard_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import asyncio as _asyncio
        _Sub=type('_Sub',(mod.BasePlatformAdapter,),{'connect':lambda self:None,'disconnect':lambda self:None,'get_chat_info':lambda self,cid:{},'send':lambda self,*a,**kw:None})
        _obj=_Sub.__new__(_Sub)
        _cur=_asyncio.Event(); _other=_asyncio.Event()
        _obj._active_sessions={'sk': _cur} if fx.get('has_current') else {}
        _guard=(_cur if fx.get('is_same') else _other) if fx.get('guard_given') else None
        _obj._release_session_guard('sk',guard=_guard)
        return str('sk' in _obj._active_sessions)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
