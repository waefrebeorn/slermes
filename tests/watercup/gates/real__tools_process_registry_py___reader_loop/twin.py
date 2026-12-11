'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='terminal_backends/process_registry.py'
    PY_FN='_reader_loop'
    C_FN='cc918_reader_loop_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, threading as _threading
        def _eof_read(n=4096):
            raise EOFError()
        _pty=_types.SimpleNamespace(read=_eof_read)
        _session=_types.SimpleNamespace(_pty=_pty,exited=False,_lock=_threading.Lock(),output_buffer='',_watch_disabled=True,watch_patterns=[],sandbox_key=None,notify_on_complete=False)
        _self=_types.SimpleNamespace(_emit_output=lambda s,c: None,_check_watch_patterns=lambda s,t: None,_move_to_finished=lambda s: False,_reconcile_local_exit=lambda s: None,_finish_reader=lambda *a,**k: None)
        _session._pty=None
        _session._proc=_types.SimpleNamespace(stdout=_types.SimpleNamespace(read1=lambda n=4096: b''),poll=lambda: 0,wait=lambda: 0,returncode=0)
        _session.process=_session._proc
        _r=mod.ProcessRegistry._reader_loop(_self,_session)
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
