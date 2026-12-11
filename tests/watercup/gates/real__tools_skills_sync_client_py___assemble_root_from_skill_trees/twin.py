'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='_assemble_root_from_skill_trees'
    C_FN='cc524_assemble_root_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        import json as _j
        _cap={}
        _o1=getattr(mod,'_build_root_tree',None)
        def _brt(node,objects,manifest_hash=None):
            _cap['node']=node; return 'rootbuilt'
        if _o1 is not None: mod._build_root_tree=_brt
        try:
            _r=mod._assemble_root_from_skill_trees(object(), fx.get('skill_trees') or {}, object())
            return _r+'|'+_j.dumps(_cap.get('node') or {},sort_keys=True)
        finally:
            if _o1 is not None: mod._build_root_tree=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
