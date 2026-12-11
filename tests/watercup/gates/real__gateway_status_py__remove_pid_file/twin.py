'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='remove_pid_file'
    C_FN='cc554_remove_pid_file_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _cap={'unlinked':False,'cleared':False}
        class _P:
            def unlink(self,missing_ok=False): _cap['unlinked']=True
        _saved={}
        def _patch(name,val):
            _saved[name]=getattr(mod,name,None); setattr(mod,name,val)
        _patch('_get_pid_path',lambda: _P())
        _patch('_read_json_file',lambda path,bare_pid_ok=False: {})
        _patch('_pid_from_record',lambda record: None)
        _patch('_clear_running_pid_cache',lambda: _cap.update(cleared=True))
        try:
            mod.remove_pid_file()
            return f"{_cap['unlinked']}|{_cap['cleared']}"
        finally:
            for _n,_v in _saved.items():
                if _v is not None: setattr(mod,_n,_v)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
