'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='set_device_name'
    C_FN='cc500_set_device_name_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        import pathlib as _pl
        class _Parent:
            def mkdir(self,parents=False,exist_ok=False): pass
        class _FakePath:
            parent=_Parent()
            def write_text(self,text,encoding=None): pass
            def __truediv__(self,name): return self
        _o1=getattr(mod,'_skills_dir',None)
        if _o1 is not None: mod._skills_dir=lambda: _FakePath()
        try:
            return mod.set_device_name(fx.get('name'))
        except Exception as _e:
            return 'ERROR:'+type(_e).__name__
        finally:
            if _o1 is not None: mod._skills_dir=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
