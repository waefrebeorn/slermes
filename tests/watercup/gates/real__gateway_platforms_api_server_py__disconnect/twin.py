'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='APIServerAdapter.disconnect'
    C_FN='cc700_disconnect_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        _oldr=getattr(mod,'_api_runs',None); _oldd=getattr(mod,'_api_drain',None)
        async def _close(s): return None
        mod._api_runs=_types.SimpleNamespace(retire_api_turn_executor=lambda: None)
        mod._api_drain=_types.SimpleNamespace(close_stores_after_drain=_close)
        _self=_types.SimpleNamespace(name='fake',_mark_disconnected=lambda: None,_site=None,_runner=None,_app='app')
        try:
            _asyncio.run(mod.APIServerAdapter.disconnect(_self))
            return 'done|'+str(_self._app)
        finally: mod._api_runs=_oldr; mod._api_drain=_oldd

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
