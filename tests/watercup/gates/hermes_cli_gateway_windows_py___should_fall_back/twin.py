'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway_windows.py'
    PY_FN='_should_fall_back'
    C_FN='cc475_should_fall_back_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _o1=getattr(mod,'_FALLBACK_PATTERNS',None)
        mod._FALLBACK_PATTERNS=_types.SimpleNamespace(search=lambda s: object() if fx.get('pattern_hit') else None)
        try: return str(mod._should_fall_back(int(fx.get('code') or 0),'detail'))
        finally:
            if _o1 is not None: mod._FALLBACK_PATTERNS=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
