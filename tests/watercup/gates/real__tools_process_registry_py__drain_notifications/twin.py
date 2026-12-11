'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='terminal_backends/process_registry.py'
    PY_FN='drain_notifications'
    C_FN='cc910_drain_notifications_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        from collections import deque as _deque
        _self=_types.SimpleNamespace(restore_completions=lambda: None,_notifications=_deque(),_pending_notifications=_deque(),_notification_queue=_deque(),_pending=_deque(),_lock=__import__('threading').Lock(),completion_queue=__import__('queue').Queue())
        _r=mod.ProcessRegistry.drain_notifications(_self)
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
