'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cli.py'
    PY_FN='_reset_terminal_input_modes_on_exit'
    C_FN='cc778_reset_terminal_input_modes_on_exit_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._reset_terminal_input_modes_on_exit.__globals__
        _old=_g.get('_tui_input_modes_active')
        _g['_tui_input_modes_active']=False
        try:
            mod._reset_terminal_input_modes_on_exit()
            return 'done'
        finally: _g['_tui_input_modes_active']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
