'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='cmd_update'
    C_FN='cc655_cmd_update_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _fake=_types.ModuleType('hermes_cli.update_owning_install')
        def _raise(root): raise SystemExit(int(fx.get('code') or 0))
        _fake.retarget_to_owning_install=_raise
        _saved=_sys.modules.get('hermes_cli.update_owning_install'); _sys.modules['hermes_cli.update_owning_install']=_fake
        try:
            mod.cmd_update(_types.SimpleNamespace(gateway=False))
            return 'done'
        except SystemExit as _e:
            return f'exit:{_e.code}'
        finally:
            if _saved is None: _sys.modules.pop('hermes_cli.update_owning_install',None)
            else: _sys.modules['hermes_cli.update_owning_install']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
