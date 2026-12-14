'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth_nous.py'
    PY_FN='step_up_nous_billing_scope'
    C_FN='cc760_step_up_nous_billing_scope_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _olds={}
        for _k,_v in [('get_provider_auth_state',lambda p: {}),('_nous_device_code_login',lambda **k: {'scope':'billing:manage'}),('_save_active_provider_state',lambda *a,**k: None),('_mirror_nous_state_best_effort',lambda s: None),('nous_install_scope',lambda s: s),('drain',lambda: None)]:
            _olds[_k]=mod.__dict__.get(_k); mod.__dict__[_k]=_v
        try:
            _r=mod.step_up_nous_billing_scope(open_browser=False)
            return str(_r)
        finally:
            for _k in _olds: mod.__dict__[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
