'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='_skill_dir_fingerprint'
    C_FN='cc511_skill_fingerprint_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        import pathlib as _pl
        class _F:
            def __init__(self,rel,content): self._rel=rel; self._content=content
            def is_file(self): return True
            def __lt__(self,other): return self._rel<other._rel
            def relative_to(self,other):
                return _pl.PurePosixPath(self._rel)
            def read_bytes(self):
                if fx.get('raises'): raise OSError('x')
                return self._content.encode('utf-8')
        class _Root:
            def rglob(self,pat): return [_F(e[0],e[1]) for e in (fx.get('files') or [])]
        return mod._skill_dir_fingerprint(_Root())

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
