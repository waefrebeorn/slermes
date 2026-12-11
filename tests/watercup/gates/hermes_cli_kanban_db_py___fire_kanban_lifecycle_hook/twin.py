'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban_db.py'
    PY_FN='_fire_kanban_lifecycle_hook'
    C_FN='cc572_fire_lifecycle_hook_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _fake=_types.ModuleType('hermes_cli.lifecycle')
        def _hook(event,task_id=None,profile_name=None,**fields):
            if fx.get('raises'): raise RuntimeError('boom')
        _fake.invoke_hook=_hook
        _saved=_sys.modules.get('hermes_cli.lifecycle'); _sys.modules['hermes_cli.lifecycle']=_fake
        _o1=getattr(mod,'_hook_profile_name',None)
        if _o1 is not None: mod._hook_profile_name=lambda: 'default'
        try:
            mod._fire_kanban_lifecycle_hook('created','t1')
            return 'done'
        finally:
            if _saved is None: _sys.modules.pop('hermes_cli.lifecycle',None)
            else: _sys.modules['hermes_cli.lifecycle']=_saved
            if _o1 is not None: mod._hook_profile_name=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
