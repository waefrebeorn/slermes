'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter_auth.py'
    PY_FN='RelayAdapter._start_revocation_monitor'
    C_FN='cc529_start_revocation_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import asyncio as _asyncio
        _obj=mod.RelayAdapter.__new__(mod.RelayAdapter)
        class _Task:
            def done(self): return True
        _obj._revocation_monitor=None if not fx.get('has_live') else _types_task()
        def _types_task():
            return _Task()
        if fx.get('has_live'):
            class _Live:
                def done(self): return False
            _obj._revocation_monitor=_Live()
        _cap={'created':False}
        _orig_create=_asyncio.create_task
        def _fake_create(coro,name=None):
            _cap['created']=True
            try: coro.close()
            except Exception: pass
            if fx.get('create_raises'): raise RuntimeError('no loop')
            return _Task()
        _asyncio.create_task=_fake_create
        try:
            _obj._start_revocation_monitor()
            return str(_cap['created'])
        finally:
            _asyncio.create_task=_orig_create

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
