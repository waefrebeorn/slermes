'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='_write_org_provenance'
    C_FN='cc501_write_provenance_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        import sys as _sys, types as _types
        _cap={'text':None}
        class _Dest:
            def mkdir(self,parents=False,exist_ok=False):
                if fx.get('raises'): raise OSError('x')
            def __truediv__(self,name):
                class _F:
                    def mkdir(self,parents=False,exist_ok=False): pass
                    def write_text(self,text,encoding=None): _cap['text']=text
                    def __truediv__(self,name): return self
                return _F()
        _o1=getattr(mod,'_org_dir',None)
        if _o1 is not None: mod._org_dir=lambda: _Dest()
        _fake=_types.ModuleType('agent.skill_utils'); _fake.ORG_PROVENANCE_FILE='.org_provenance.json'
        _saved=_sys.modules.get('agent.skill_utils'); _sys.modules['agent.skill_utils']=_fake
        try:
            mod._write_org_provenance('org1', fx.get('data') or {})
            return _cap['text'] if _cap['text'] is not None else 'False'
        finally:
            if _o1 is not None: mod._org_dir=_o1
            if _saved is None: _sys.modules.pop('agent.skill_utils',None)
            else: _sys.modules['agent.skill_utils']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
