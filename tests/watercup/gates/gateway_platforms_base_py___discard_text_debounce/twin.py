'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='BasePlatformAdapter._discard_text_debounce'
    C_FN='cc659_discard_text_debounce_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, sys as _sys
        _fake=_types.ModuleType('gateway.session_ingress_burst'); _fake.discard_busy_burst=lambda s,k: None
        _saved=_sys.modules.get('gateway.session_ingress_burst'); _sys.modules['gateway.session_ingress_burst']=_fake
        _self=_types.SimpleNamespace(_text_debounce_store=lambda: {})
        try:
            mod.BasePlatformAdapter._discard_text_debounce(_self,'sess1')
            return 'done'
        finally:
            if _saved is None: _sys.modules.pop('gateway.session_ingress_burst',None)
            else: _sys.modules['gateway.session_ingress_burst']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
