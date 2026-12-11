'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='GatewayRunner._handle_blueprint_command'
    C_FN='cc1013_handle_blueprint_command_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _aio, sys as _sys
        _fake=_types.ModuleType('hermes_cli.blueprint_cmd')
        _fake.handle_blueprint_command=lambda *a,**k: 'bp1'
        _fake.BlueprintCommandResult=lambda x: x
        _saved=_sys.modules.get('hermes_cli.blueprint_cmd')
        _sys.modules['hermes_cli.blueprint_cmd']=_fake
        _old=getattr(mod,'_command_origin_for_source',None)
        mod._command_origin_for_source=lambda s: 'orig'
        _ev=_types.SimpleNamespace(get_command_args=lambda: '',source=object())
        _self=_types.SimpleNamespace()
        try:
            _r=_aio.run(mod.GatewayRunner._handle_blueprint_command(_self,_ev))
            return str(_r)
        finally:
            if _old is None: del mod._command_origin_for_source
            else: mod._command_origin_for_source=_old
            if _saved is None: _sys.modules.pop('hermes_cli.blueprint_cmd',None)
            else: _sys.modules['hermes_cli.blueprint_cmd']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
