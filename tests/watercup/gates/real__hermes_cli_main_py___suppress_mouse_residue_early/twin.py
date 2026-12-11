'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='_suppress_mouse_residue_early'
    C_FN='cc643_suppress_mouse_residue_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import os as _os
        _saved=_os.environ.get('HERMES_TUI_NO_EARLY_DISABLE')
        if fx.get('optout'): _os.environ['HERMES_TUI_NO_EARLY_DISABLE']='1'
        elif 'HERMES_TUI_NO_EARLY_DISABLE' in _os.environ: del _os.environ['HERMES_TUI_NO_EARLY_DISABLE']
        try:
            mod._suppress_mouse_residue_early()
            return 'done'
        finally:
            if _saved is None: _os.environ.pop('HERMES_TUI_NO_EARLY_DISABLE',None)
            else: _os.environ['HERMES_TUI_NO_EARLY_DISABLE']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
