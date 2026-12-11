'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='resolve_org_identity'
    C_FN='cc520_resolve_org_identity_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu, copy as _copy
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        import json as _j
        _o1=getattr(mod,'resolve_identity',None)
        def _ri():
            if fx.get('err'): raise mod.SyncInertError(fx.get('err'))
            return _copy.deepcopy(fx.get('identity') or {})
        if _o1 is not None: mod.resolve_identity=_ri
        try:
            return _j.dumps(mod.resolve_org_identity(),sort_keys=True)
        except Exception as _e:
            return 'ERROR:'+type(_e).__name__+':'+str(_e)
        finally:
            if _o1 is not None: mod.resolve_identity=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
