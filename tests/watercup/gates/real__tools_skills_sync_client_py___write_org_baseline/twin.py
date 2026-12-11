'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='_write_org_baseline'
    C_FN='cc498_write_baseline_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        import types as _types
        _cap={'text':None}
        class _Parent:
            def mkdir(self,parents=False,exist_ok=False):
                if fx.get('raises'): raise OSError('x')
        class _FakePath:
            parent=_Parent()
            def write_text(self,text,encoding=None): _cap['text']=text
        _o1=getattr(mod,'_org_baseline_path',None)
        if _o1 is not None: mod._org_baseline_path=lambda org_id: _FakePath()
        try:
            mod._write_org_baseline('org1', fx.get('baseline') or {})
            return _cap['text'] if _cap['text'] is not None else 'False'
        finally:
            if _o1 is not None: mod._org_baseline_path=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
