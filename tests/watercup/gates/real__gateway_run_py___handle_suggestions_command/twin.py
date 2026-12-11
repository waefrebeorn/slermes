'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='GatewayRunner._handle_suggestions_command'
    C_FN='cc1031_handle_suggestions_command_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, sys as _sys, asyncio as _aio
        _fake=_types.ModuleType('hermes_cli.suggestions_cmd'); _fake.handle_suggestions_command=lambda *a,**k: 'sugg1'
        _saved=_sys.modules.get('hermes_cli.suggestions_cmd'); _sys.modules['hermes_cli.suggestions_cmd']=_fake
        _old=getattr(mod,'_command_origin_for_source',None); mod._command_origin_for_source=lambda s: 'orig'
        _ev=_types.SimpleNamespace(get_command_args=lambda: '',source=object())
        try:
            _r=_aio.run(mod.GatewayRunner._handle_suggestions_command(_types.SimpleNamespace(),_ev))
            return str(_r)
        finally:
            if _old is None: del mod._command_origin_for_source
            else: mod._command_origin_for_source=_old
            if _saved is None: _sys.modules.pop('hermes_cli.suggestions_cmd',None)
            else: _sys.modules['hermes_cli.suggestions_cmd']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
