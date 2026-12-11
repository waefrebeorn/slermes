'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='read_manifest_of_root'
    C_FN='cc514_read_manifest_root_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        import json as _j
        class _Client:
            def get_tree_json(self,h):
                if fx.get('tree_raises'): raise RuntimeError('x')
                ents=[{'name':'sync-manifest','kind':'blob','hash':'bh'}] if fx.get('has_entry') else []
                return {'entries': ents}
            def get_object(self,h):
                if fx.get('blob_raises'): raise RuntimeError('x')
                man={'type':'sync-manifest','version':1,'skills':[{'name':k,'enabled':v} for k,v in (fx.get('manifest') or {}).items()]}
                return ('blob', b'bad' if fx.get('bad_manifest') else _j.dumps(man).encode('utf-8'))
        _o1=getattr(mod,'SYNC_MANIFEST_ENTRY_NAME',None); _o2=getattr(mod,'KIND_BLOB',None)
        _o3=getattr(mod,'parse_sync_manifest',None)
        if _o1 is not None: mod.SYNC_MANIFEST_ENTRY_NAME='sync-manifest'
        if _o2 is not None: mod.KIND_BLOB='blob'
        try:
            _r=mod.read_manifest_of_root(_Client(),'root1')
            return _j.dumps(_r,sort_keys=True) if _r is not None else 'None'
        finally:
            if _o1 is not None: mod.SYNC_MANIFEST_ENTRY_NAME=_o1
            if _o2 is not None: mod.KIND_BLOB=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
