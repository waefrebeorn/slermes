'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cron/scheduler.py'
    PY_FN='_resolve_cron_disabled_toolsets'
    C_FN='cc457_resolve_disabled_toolsets_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _su=__import__('agent.skill_utils',fromlist=['parse_config_string_list'])
        _o1=getattr(_su,'parse_config_string_list',None); _su.parse_config_string_list=lambda v: list(fx.get('user_disabled') or [])
        _cfg={'cron':{'allow_agent_scheduling': bool(fx.get('allow_sched'))},'agent':{'disabled_toolsets': 'x'}}
        try: return str(mod._resolve_cron_disabled_toolsets(_cfg))
        finally:
            if _o1 is not None: _su.parse_config_string_list=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
