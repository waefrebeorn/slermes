'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_systemd_operational'
    C_FN='cc455_systemd_operational_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _o1=getattr(mod,'_run_systemctl',None)
        def _fake(args,system=False,timeout=5,**kw):
            if fx.get('raises'): raise RuntimeError('x')
            return _types.SimpleNamespace(stdout=fx.get('stdout') or '')
        if _o1 is not None: mod._run_systemctl=_fake
        try: return str(mod._systemd_operational(False))
        finally:
            if _o1 is not None: mod._run_systemctl=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
