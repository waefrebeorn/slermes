'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='_file_cache_signature'
    C_FN='cc555_file_cache_signature_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        class _P:
            def stat(self):
                if not fx.get('exists'): raise OSError('missing')
                return _types.SimpleNamespace(st_mtime_ns=int(fx.get('mtime') or 0),st_size=int(fx.get('size') or 0))
        return str(mod._file_cache_signature(_P()))

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
