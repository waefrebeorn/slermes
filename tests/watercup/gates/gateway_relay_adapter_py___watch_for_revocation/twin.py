'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter_auth.py'
    PY_FN='RelayAdapter._watch_for_revocation'
    C_FN='cc529_watch_revocation_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import asyncio as _asyncio, types as _types
        _obj=mod.RelayAdapter.__new__(mod.RelayAdapter)
        _obj._transport=None if fx.get('transport_none') else _types.SimpleNamespace(auth_revoked=True)
        _cap={'fatal':False}
        _obj._set_fatal_error=lambda *a,**kw: _cap.update(fatal=True)
        async def _nfe(): pass
        _obj._notify_fatal_error=_nfe
        _asyncio.run(_obj._watch_for_revocation(0))
        return str(_cap['fatal'])

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
