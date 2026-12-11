'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway_windows.py'
    PY_FN='_is_running_as_admin'
    C_FN='cc453_is_admin_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _o1=getattr(mod,'_assert_windows',None)
        if _o1 is not None: mod._assert_windows=lambda: None
        _acl=__import__('hermes_dir_acl',fromlist=['process_is_elevated'])
        _o2=getattr(_acl,'process_is_elevated',None); _acl.process_is_elevated=lambda: bool(fx.get('elevated'))
        try: return str(mod._is_running_as_admin())
        finally:
            if _o1 is not None: mod._assert_windows=_o1
            if _o2 is not None: _acl.process_is_elevated=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
