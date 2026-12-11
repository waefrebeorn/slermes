'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='terminal_backends/process_registry.py'
    PY_FN='_resolve_prefix'
    C_FN='cc897_resolve_prefix_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import terminal_backends.process_registry as _reg
        import types as _types, threading as _threading
        _self=_types.SimpleNamespace(_MIN_PREFIX_CHARS=4,_running={},_finished={},_lock=_threading.Lock())
        _r=_reg.ProcessRegistry._resolve_prefix(_self,'ab')
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
