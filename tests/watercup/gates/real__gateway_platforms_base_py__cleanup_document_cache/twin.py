'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='cleanup_document_cache'
    C_FN='cc674_cleanup_document_cache_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _fn=getattr(mod,'cleanup_document_cache')
        _old=_fn.__globals__.get('unlink_files_older_than')
        _fn.__globals__['unlink_files_older_than']=lambda *a,**k: 7
        try: return str(_fn())
        finally:
            if _old is not None: _fn.__globals__['unlink_files_older_than']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
