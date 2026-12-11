'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cli.py'
    PY_FN='set_approval_callback'
    C_FN='cc786_set_approval_callback_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _rec=[]
        _key='tools.terminal_tool'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.set_approval_callback=lambda cb: _rec.append(cb)
        _sys.modules[_key]=_fake
        try:
            mod.set_approval_callback('cb')
            return str(_rec[0])
        finally:
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
