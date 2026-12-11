'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='go_dormant'
    C_FN='cc463_go_dormant_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import asyncio as _aio, types as _types
        _Sub=type('_Sub',(mod.RelayAdapter,),{'connect':lambda self:None,'disconnect':lambda self:None,'get_chat_info':lambda self,cid:{},'send':lambda self,*a,**kw:None})
        _self=_Sub.__new__(_Sub)
        if fx.get('has'):
            def _gd():
                if fx.get('raises'): raise RuntimeError('x')
                return bool(fx.get('result'))
            _self._transport=_types.SimpleNamespace(go_dormant=_gd)
        else:
            _self._transport=_types.SimpleNamespace()
        return str(_aio.run(_self.go_dormant()))

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
