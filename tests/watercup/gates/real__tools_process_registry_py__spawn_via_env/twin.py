'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='terminal_backends/process_registry.py'
    PY_FN='spawn_via_env'
    C_FN='cc919_spawn_via_env_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _env=_types.SimpleNamespace(get_temp_dir=lambda: '/tmp',execute=lambda *a,**k: {'output':'','returncode':1})
        _self=_types.SimpleNamespace(_env_temp_dir=lambda env: '/tmp',_new_session=lambda *a,**k: _types.SimpleNamespace(id='proc_x',cwd='/w',pid=None))
        try:
            _r=mod.ProcessRegistry.spawn_via_env(_self,_env,'echo hi')
            return str(_r)
        except RuntimeError as _e:
            return 'raised:RuntimeError:'+str(_e)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
