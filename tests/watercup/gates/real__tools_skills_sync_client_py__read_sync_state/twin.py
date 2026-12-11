'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='read_sync_state'
    C_FN='cc517_read_sync_state_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        import json as _j
        class _P:
            def __init__(self,exists,data): self._e=exists; self._d=data
            def exists(self): return self._e
            def read_text(self,encoding=None):
                if fx.get('read_raises'): raise OSError('x')
                return _j.dumps(self._d)
            def unlink(self): pass
        _o1=getattr(mod,'_sync_state_path',None); _o2=getattr(mod,'_legacy_sync_state_path',None); _o3=getattr(mod,'write_sync_state',None)
        if _o1 is not None: mod._sync_state_path=lambda: _P(bool(fx.get('new_exists')), fx.get('new_data'))
        if _o2 is not None: mod._legacy_sync_state_path=lambda: _P(bool(fx.get('legacy_exists')), fx.get('legacy_data'))
        if _o3 is not None: mod.write_sync_state=lambda data: None
        try: return _j.dumps(mod.read_sync_state(),sort_keys=True)
        finally:
            if _o1 is not None: mod._sync_state_path=_o1
            if _o2 is not None: mod._legacy_sync_state_path=_o2
            if _o3 is not None: mod.write_sync_state=_o3

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
