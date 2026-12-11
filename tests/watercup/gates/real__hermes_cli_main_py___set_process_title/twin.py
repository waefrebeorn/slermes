'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='_set_process_title'
    C_FN='cc640_set_process_title_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys
        _saved=_sys.modules.get('setproctitle')
        _sys.modules['setproctitle']=None
        try:
            mod._set_process_title()
            return 'done'
        finally:
            if _saved is None: _sys.modules.pop('setproctitle',None)
            else: _sys.modules['setproctitle']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
