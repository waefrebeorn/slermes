'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_wait_for_user_dbus_socket'
    C_FN='cc480_wait_dbus_socket_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _cap={'ensure':False}
        _o1=getattr(mod,'poll_until',None)
        if _o1 is not None: mod.poll_until=lambda fn,timeout,interval: bool(fx.get('poll_ok'))
        _o2=getattr(mod,'_ensure_user_systemd_env',None)
        if _o2 is not None: mod._ensure_user_systemd_env=lambda: _cap.update(ensure=True)
        try:
            _r=mod._wait_for_user_dbus_socket(0.1)
            return f"{_r}|{_cap['ensure']}"
        finally:
            if _o1 is not None: mod.poll_until=_o1
            if _o2 is not None: mod._ensure_user_systemd_env=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
