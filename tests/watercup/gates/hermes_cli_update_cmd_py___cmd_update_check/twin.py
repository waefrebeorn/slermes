'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd.py'
    PY_FN='_cmd_update_check'
    C_FN='cc805_cmd_update_check_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _key='hermes_cli.update_contract'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key)
        _fake.evaluate_update_admission=lambda root: _types.SimpleNamespace(message='m')
        _fake.record_refusal_receipt=lambda r: None
        _sys.modules[_key]=_fake
        import hermes_cli as _pkg; _oldattr=getattr(_pkg,'update_contract',None); _pkg.update_contract=_fake
        try:
            mod._cmd_update_check()
            return 'noexit'
        except SystemExit as _e:
            return f'exit:{_e.code}'
        finally:
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old
            _pkg.update_contract=_oldattr

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
