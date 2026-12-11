'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_user_systemd_private_socket_path'
    C_FN='cc615_user_private_socket_path_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _g=mod._user_systemd_private_socket_path.__globals__
        _saved=_g.get('_user_runtime_dir'); _g['_user_runtime_dir']=lambda: _pl.PurePosixPath(str(fx.get('runtime')))
        try: return str(mod._user_systemd_private_socket_path())
        finally:
            if _saved is not None: _g['_user_runtime_dir']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
