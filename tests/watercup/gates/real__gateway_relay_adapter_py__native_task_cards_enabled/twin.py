'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='native_task_cards_enabled'
    C_FN='cc724_native_task_cards_enabled_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _self=_types.SimpleNamespace(descriptor=_types.SimpleNamespace(platform='telegram',supported_ops=())); _self.supports_native_task_cards=lambda: mod.RelayAdapter.supports_native_task_cards(_self)
        return str(mod.RelayAdapter.native_task_cards_enabled(_self))

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
