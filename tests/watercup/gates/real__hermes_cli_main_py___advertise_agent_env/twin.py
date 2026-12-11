'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='_advertise_agent_env'
    C_FN='cc471_advertise_env_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import os as _os
        _saved=dict(_os.environ)
        if fx.get('existing_ai') is None: _os.environ.pop('AI_AGENT',None)
        else: _os.environ['AI_AGENT']=fx.get('existing_ai')
        _os.environ.pop('HERMES_AGENT',None)
        try:
            mod._advertise_agent_env()
            return f"{_os.environ.get('AI_AGENT','')}|{_os.environ.get('HERMES_AGENT','')}"
        finally:
            _os.environ.clear(); _os.environ.update(_saved)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
