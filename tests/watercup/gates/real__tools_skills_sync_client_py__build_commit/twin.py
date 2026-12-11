'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='build_commit'
    C_FN='cc522_build_commit_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        _cap={'data':None}
        class _Objs:
            def add(self,kind,data):
                _cap['data']=data
                return mod.wire_address(data)
        _o1=getattr(mod,'ARTIFACT_TYPE_SKILL',None); _o2=getattr(mod,'KIND_COMMIT',None)
        if _o1 is not None: mod.ARTIFACT_TYPE_SKILL=fx.get('artifact_type') or 'skill'
        if _o2 is not None: mod.KIND_COMMIT='commit'
        try:
            _addr=mod.build_commit(fx.get('tree') or '', list(fx.get('parents') or []), owner=fx.get('owner') or '', device=fx.get('device') or '', message=fx.get('message') or '', objects=_Objs(), ts=fx.get('ts'))
            return _addr+'|'+_cap['data'].decode('utf-8')
        finally:
            if _o1 is not None: mod.ARTIFACT_TYPE_SKILL=_o1
            if _o2 is not None: mod.KIND_COMMIT=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
