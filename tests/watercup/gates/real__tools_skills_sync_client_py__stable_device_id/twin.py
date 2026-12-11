'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='stable_device_id'
    C_FN='cc501_stable_device_id_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        import os as _os
        class _FakePath:
            def exists(self): return bool(fx.get('file_exists'))
            def read_text(self,encoding=None): return fx.get('file_val') or ''
            @property
            def parent(self):
                class _P:
                    def mkdir(self,parents=False,exist_ok=False): pass
                return _P()
            def write_text(self,text,encoding=None):
                if fx.get('write_raises'): raise OSError('x')
            def __truediv__(self,name): return self
        _o1=getattr(mod,'_skills_dir',None)
        if _o1 is not None: mod._skills_dir=lambda: _FakePath()
        _o2=getattr(mod,'_default_device_label',None)
        if _o2 is not None: mod._default_device_label=lambda: fx.get('default_label') or ''
        _saved=_os.environ.get('HERMES_SYNC_DEVICE_NAME')
        if fx.get('env_name') is None: _os.environ.pop('HERMES_SYNC_DEVICE_NAME',None)
        else: _os.environ['HERMES_SYNC_DEVICE_NAME']=fx.get('env_name')
        try: return mod.stable_device_id()
        finally:
            if _o1 is not None: mod._skills_dir=_o1
            if _o2 is not None: mod._default_device_label=_o2
            if _saved is None: _os.environ.pop('HERMES_SYNC_DEVICE_NAME',None)
            else: _os.environ['HERMES_SYNC_DEVICE_NAME']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
