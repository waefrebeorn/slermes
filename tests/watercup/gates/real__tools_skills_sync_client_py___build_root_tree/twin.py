'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='_build_root_tree'
    C_FN='cc523_build_root_tree_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        class _Objs:
            def add(self,kind,data): return mod.wire_address(data)
        _saved={}
        for _n,_v in [('KIND_TREE','tree'),('KIND_BLOB','blob'),('MODE_DIR','dir'),('MODE_FILE','file'),('SYNC_MANIFEST_ENTRY_NAME','sync-manifest')]:
            _saved[_n]=getattr(mod,_n,None); setattr(mod,_n,_v)
        try: return mod._build_root_tree(fx.get('node') or {}, _Objs(), manifest_hash=fx.get('manifest_hash'))
        finally:
            for _n,_v in _saved.items():
                if _v is not None: setattr(mod,_n,_v)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
