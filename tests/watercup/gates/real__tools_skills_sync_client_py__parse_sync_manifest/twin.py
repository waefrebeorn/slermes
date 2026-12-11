'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='parse_sync_manifest'
    C_FN='cc504_parse_manifest_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        import json as _j
        _data=b'not json' if fx.get('bad_json') else _j.dumps(fx.get('value')).encode('utf-8')
        _o1=getattr(mod,'SYNC_MANIFEST_TYPE',None); _o2=getattr(mod,'SYNC_MANIFEST_VERSION',None)
        if _o1 is not None: mod.SYNC_MANIFEST_TYPE='sync-manifest'
        if _o2 is not None: mod.SYNC_MANIFEST_VERSION=1
        try:
            _r=mod.parse_sync_manifest(_data)
            return _j.dumps(_r,sort_keys=True) if _r is not None else 'None'
        finally:
            if _o1 is not None: mod.SYNC_MANIFEST_TYPE=_o1
            if _o2 is not None: mod.SYNC_MANIFEST_VERSION=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
