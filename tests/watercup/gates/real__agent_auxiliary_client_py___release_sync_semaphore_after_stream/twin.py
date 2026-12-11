'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='_release_sync_semaphore_after_stream'
    C_FN='cc857_release_sync_semaphore_after_stream_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _rec=[]
        _sem=_types.SimpleNamespace(release=lambda: _rec.append(1))
        list(mod._release_sync_semaphore_after_stream(iter(['a']),_sem))
        return str(len(_rec))

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
