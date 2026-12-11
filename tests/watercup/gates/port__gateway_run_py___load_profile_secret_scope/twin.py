'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='_load_profile_secret_scope'
    C_FN='cc994_load_profile_secret_scope_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        from pathlib import Path as _P
        import hermes_cli.env_loader as _el, tui_gateway.launch_profile_policy as _lp
        _o1=_el.hydrate_profile_secret_sources; _o2=_lp.owner_secret_scope
        _el.hydrate_profile_secret_sources=lambda p: None
        _lp.owner_secret_scope=lambda p: {}
        try:
            _r=mod._load_profile_secret_scope(_P('nope_p'))
            return str(_r)
        finally:
            _el.hydrate_profile_secret_sources=_o1; _lp.owner_secret_scope=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
