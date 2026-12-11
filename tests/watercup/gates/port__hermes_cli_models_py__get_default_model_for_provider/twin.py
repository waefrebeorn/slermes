'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/models.py'
    PY_FN='get_default_model_for_provider'
    C_FN='cc476_default_model_for_provider_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _o1=getattr(mod,'static_catalog',None)
        if _o1 is not None: mod.static_catalog=lambda p: list(fx.get('models') or [])
        _o2=getattr(mod,'_SILENT_DEFAULT_PROVIDERS',None); mod._SILENT_DEFAULT_PROVIDERS={'nous'} if fx.get('in_silent') else set()
        _o3=getattr(mod,'get_preferred_silent_default_model',None)
        if _o3 is not None: mod.get_preferred_silent_default_model=lambda p: fx.get('preferred')
        _prov=__import__('providers',fromlist=['get_provider_profile'])
        _o4=getattr(_prov,'get_provider_profile',None)
        def _gpp(pid):
            if not fx.get('profile_ok'): return None
            return _types.SimpleNamespace(fallback_models=[fx.get('fallback')] if fx.get('fallback') else [],auth_type='oauth_external',supports_model_listing=False)
        _prov.get_provider_profile=_gpp
        try: return mod.get_default_model_for_provider('nous')
        finally:
            if _o1 is not None: mod.static_catalog=_o1
            if _o2 is not None: mod._SILENT_DEFAULT_PROVIDERS=_o2
            if _o3 is not None: mod.get_preferred_silent_default_model=_o3
            if _o4 is not None: _prov.get_provider_profile=_o4

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
