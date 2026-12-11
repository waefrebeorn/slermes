'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cli.py'
    PY_FN='finalize_preloaded_skills'
    C_FN='cc786_finalize_preloaded_skills_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _self=_types.SimpleNamespace(_preload_skills_finalized=False,_preload_skills_thread=None)
        mod.HermesCLI.finalize_preloaded_skills(_self)
        return str(_self._preload_skills_finalized)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
