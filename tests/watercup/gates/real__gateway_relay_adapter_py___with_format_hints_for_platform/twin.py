'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='RelayAdapter._with_format_hints_for_platform'
    C_FN='cc525_format_hints_platform_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, json as _j
        _obj=mod.RelayAdapter.__new__(mod.RelayAdapter)
        _neg=_types.SimpleNamespace(platform='negotiated-plat') if fx.get('negotiated_present') else None
        _obj.descriptor=_types.SimpleNamespace(platform=fx.get('scalar_platform'))
        _o1=getattr(mod.RelayAdapter,'_negotiated_descriptor',None)
        if _o1 is not None: mod.RelayAdapter._negotiated_descriptor=lambda self,p: _neg
        _o2=getattr(mod.RelayAdapter,'_format_hints',None)
        if _o2 is not None: mod.RelayAdapter._format_hints=lambda self,d,p: (fx.get('hints') or {}) if d is not None else {}
        try:
            _r=_obj._with_format_hints_for_platform(fx.get('platform') or '', fx.get('metadata'))
            return _j.dumps(_r,sort_keys=True) if _r is not None else 'None'
        finally:
            if _o1 is not None: mod.RelayAdapter._negotiated_descriptor=_o1
            if _o2 is not None: mod.RelayAdapter._format_hints=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
