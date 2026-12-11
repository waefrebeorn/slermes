'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='write_sync_state'
    C_FN='cc517_write_sync_state_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        import pathlib as _pl, tempfile as _tf, shutil as _sh
        _root=_pl.Path('C:/Users/eman5/AppData/Local/hermes/cache/scratch/_b517state'); _sh.rmtree(_root,ignore_errors=True); _root.mkdir(parents=True)
        _target=_root/'.sync_state'
        _o1=getattr(mod,'_sync_state_path',None)
        if _o1 is not None: mod._sync_state_path=lambda: _target
        try:
            mod.write_sync_state(fx.get('data') or {})
            return _target.read_text(encoding='utf-8') if _target.exists() else 'False'
        finally:
            if _o1 is not None: mod._sync_state_path=_o1
            _sh.rmtree(_root,ignore_errors=True)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
