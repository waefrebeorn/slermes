'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_user_systemd_socket_ready'
    C_FN='cc615_user_systemd_socket_ready_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _g=mod._user_systemd_socket_ready.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        _patch('_user_dbus_socket_path',lambda: _pl.PurePosixPath('/run/user/1000/bus'))
        _patch('_user_systemd_private_socket_path',lambda: _pl.PurePosixPath('/run/user/1000/systemd/private'))
        _patch('_path_exists_safe',lambda p: bool(fx.get('dbus')) if str(p).endswith('/bus') else bool(fx.get('priv')))
        try: return str(mod._user_systemd_socket_ready())
        finally:
            for _n,_v in _saved.items():
                if _v is not None: _g[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
