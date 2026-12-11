'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='org_sync_available'
    C_FN='cc503_org_available_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        _o1=getattr(mod,'resolve_org_identity',None)
        def _roi():
            if fx.get('raises'): raise RuntimeError('x')
            return {}
        if _o1 is not None: mod.resolve_org_identity=_roi
        try: return str(mod.org_sync_available())
        finally:
            if _o1 is not None: mod.resolve_org_identity=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
