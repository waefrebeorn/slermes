'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_drain_session_stream_task_on_disconnect'
    C_FN='cc695_drain_session_stream_task_on_disconnect_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio
        async def _main():
            _t=_asyncio.ensure_future(_asyncio.sleep(0)); await _t
            _self=_types.SimpleNamespace(_active_run_agents={})
            await mod.APIServerAdapter._drain_session_stream_task_on_disconnect(_self,'run1',_t,interrupt_message='stop',shield_wait=False)
            return 'done'
        return _asyncio.run(_main())

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
