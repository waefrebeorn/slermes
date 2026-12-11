'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='terminal_backends/process_registry.py'
    PY_FN='_move_to_finished'
    C_FN='cc904_move_to_finished_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, threading as _threading
        _self=_types.SimpleNamespace(_lock=_threading.Lock(),_running={},_finished={},_release_job_group=lambda s: None,_publish_finished=lambda *a: None)
        _session=_types.SimpleNamespace(id='proc_x',_finish_claimed=False,exited_at=None,_proc=None,_pty_master=None,process=None,stdout=None,_completion_event=_threading.Event())
        _r=mod.ProcessRegistry._move_to_finished(_self,_session)
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
