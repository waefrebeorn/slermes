'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='RelayAdapter._descriptor_for_chat'
    C_FN='cc488_descriptor_for_chat_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _obj=mod.RelayAdapter.__new__(mod.RelayAdapter)
        _obj._platform_by_chat={'chat1': fx.get('known_platform')}
        _o1=getattr(mod.RelayAdapter,'_negotiated_descriptor',None)
        if _o1 is not None: mod.RelayAdapter._negotiated_descriptor=lambda self,p: _types.SimpleNamespace(max_message_length=fx.get('per_platform_max')) if fx.get('per_platform_max') is not None else None
        _obj.descriptor=_types.SimpleNamespace(max_message_length=int(fx.get('scalar_max') or 0))
        try: return str(_obj._descriptor_for_chat('chat1', fx.get('platform_arg')).max_message_length)
        finally:
            if _o1 is not None: mod.RelayAdapter._negotiated_descriptor=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
