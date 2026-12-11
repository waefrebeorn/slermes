'''twin b442'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='supports_systemd_services'
    C_FN='cc442_supports_systemd_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import shutil as _sh
        _o={}
        for _n,_v in [('is_linux',fx.get('is_linux')),('is_termux',fx.get('is_termux')),('is_wsl',fx.get('is_wsl')),('is_container',fx.get('is_container')),('_wsl_systemd_operational',fx.get('wsl_op')),('_systemd_operational',None)]:
            _o[_n]=getattr(mod,_n,None)
            if _n=='_systemd_operational':
                if _o[_n] is not None: mod._systemd_operational=lambda system=False: bool(fx.get('sys_op')) if system else bool(fx.get('user_op'))
            elif _o[_n] is not None:
                mod.__dict__[_n]=(lambda v: (lambda: bool(v)))(_v)
        _o_which=_sh.which; _sh.which=lambda x: '/usr/bin/systemctl' if fx.get('has_ctl') else None
        try: return str(mod.supports_systemd_services())
        finally:
            _sh.which=_o_which
            for _n,_v in _o.items():
                if _v is not None: mod.__dict__[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
