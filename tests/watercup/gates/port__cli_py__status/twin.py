'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cli.py'
    PY_FN='status'
    C_FN='cc788_status_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, datetime as _dt
        _key='hermes_cli.status_report'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.build_status_fields=lambda *a,**k: []; _fake.egress_status_lines=lambda *a,**k: []; _fake.status_lines=lambda *a,**k: []
        _sys.modules[_key]=_fake
        _self=_types.SimpleNamespace(_session_db=None,session_id='s1',agent=None,model='m1',provider=None,session_start=_dt.datetime.now(),_agent_running=False,reasoning_config=None,show_reasoning=False,_get_status_bar_snapshot=lambda: {},_console_print=lambda *a,**k: None)
        try:
            mod.HermesCLI._show_session_status(_self)
            return 'done'
        finally:
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
