'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='has_conflicting_systemd_units'
    C_FN='cc491_has_conflicting_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _o1=getattr(mod,'get_installed_systemd_scopes',None)
        if _o1 is not None: mod.get_installed_systemd_scopes=lambda: ['system']*int(fx.get('n_scopes') or 0)
        try: return str(mod.has_conflicting_systemd_units())
        finally:
            if _o1 is not None: mod.get_installed_systemd_scopes=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
