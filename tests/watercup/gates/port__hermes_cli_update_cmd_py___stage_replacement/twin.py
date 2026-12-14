'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_zip.py'
    PY_FN='_stage_replacement'
    C_FN='cc810_stage_replacement_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        try:
            mod._stage_replacement('srcx-b810','dstx-b810')
            return 'no-raise'
        except FileNotFoundError:
            return 'raised:FileNotFoundError'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
