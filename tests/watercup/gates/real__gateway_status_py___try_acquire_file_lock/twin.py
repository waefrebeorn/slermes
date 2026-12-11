'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='_try_acquire_file_lock'
    C_FN='cc550_try_acquire_lock_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import tempfile as _tf
        _fd,_p=_tf.mkstemp()
        class _H:
            def seek(self,off,*a):
                if fx.get('lock_raises') and off and off>100: raise OSError('locked')
                return 0
            def tell(self): return 0 if fx.get('empty') else 3
            def write(self,s): return len(s)
            def flush(self): pass
            def fileno(self): return _fd
        try: return str(mod._try_acquire_file_lock(_H()))
        finally: __import__('os').close(_fd)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
