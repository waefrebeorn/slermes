'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cli.py'
    PY_FN='HermesCLI.show_config'
    C_FN='cc782_show_config_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, datetime as _dt
        _self=_types.SimpleNamespace(api_key='',agent=None,model='m1',base_url='',enabled_toolsets=None,max_turns=0,verbose=False,session_start=_dt.datetime.now())
        mod.HermesCLI.show_config(_self)
        return 'done'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
