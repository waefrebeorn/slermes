'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth.py'
    PY_FN='_file_lock'
    C_FN='cc752_file_lock_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, pathlib as _pl
        _holder=_types.SimpleNamespace(depth=1)
        with mod._file_lock(_pl.Path('lock.json.lock'),_holder,1.0,'timeout'):
            pass
        return 'done|'+str(_holder.depth)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
