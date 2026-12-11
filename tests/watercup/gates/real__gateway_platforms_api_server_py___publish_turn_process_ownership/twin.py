'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_publish_turn_process_ownership'
    C_FN='cc694_publish_turn_process_ownership_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, sys as _sys
        _fake=_types.ModuleType('terminal_backends.process_registry')
        _fake.process_registry=_types.SimpleNamespace(snapshot_running_ids=lambda tid: ['p1'])
        _saved=_sys.modules.get('terminal_backends.process_registry'); _sys.modules['terminal_backends.process_registry']=_fake
        _agent=_types.SimpleNamespace()
        try:
            mod._publish_turn_process_ownership(_agent,'task1')
            return str(_agent._gateway_turn_process_task_id)+'|'+str(_agent._gateway_turn_process_baseline)+'|'+str(_agent._gateway_turn_process_epoch is not None)
        finally:
            if _saved is None: _sys.modules.pop('terminal_backends.process_registry',None)
            else: _sys.modules['terminal_backends.process_registry']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
