'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_git.py'
    PY_FN='_print_parked_branch_skip_warning'
    C_FN='cc792_print_parked_branch_skip_warning_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _g=mod._print_parked_branch_skip_warning.__globals__
        _old=_g.get('_git_stdout')
        _g['_git_stdout']=lambda *a,**k: ''
        try:
            mod._print_parked_branch_skip_warning(['git'],_pl.Path('.'),'feat','main','unknown')
            return 'done'
        finally: _g['_git_stdout']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
