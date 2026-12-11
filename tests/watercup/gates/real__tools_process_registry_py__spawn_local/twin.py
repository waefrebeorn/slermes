'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='terminal_backends/process_registry.py'
    PY_FN='spawn_local'
    C_FN='cc919_spawn_local_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _sess=_types.SimpleNamespace(id='sess1',pty_fallback=None,systemd_unit=None,cwd='/w')
        _self=_types.SimpleNamespace(_spawn_env=lambda ev: {},_new_session=lambda *a,**k: _sess,_spawn_local_pipe=lambda *a,**k: 'sess1',_spawn_local_pty=lambda *a,**k: 'sess1',_scope_argv=lambda *a,**k: ['echo','hi'],_spawn_job=lambda *a,**k: _types.SimpleNamespace(pid=4242),_safe_host_start_time=lambda pid: None,_reap_untracked=lambda *a,**k: None,_track_started=lambda *a,**k: None,_reader_loop=lambda *a,**k: None,_log_reader_loop=lambda *a,**k: None)
        _r=mod.ProcessRegistry.spawn_local(_self,'echo hi')
        return str(_r.id)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
