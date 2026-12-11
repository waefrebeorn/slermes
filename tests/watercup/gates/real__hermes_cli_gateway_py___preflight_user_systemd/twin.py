'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_preflight_user_systemd'
    C_FN='cc612_preflight_systemd_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._preflight_user_systemd.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        _patch('_ensure_user_systemd_env',lambda: None)
        _patch('_user_systemd_socket_ready',lambda: bool(fx.get('ready')))
        try:
            mod._preflight_user_systemd()
            return 'done'
        except Exception as _e:
            return f'raised:{type(_e).__name__}'
        finally:
            for _n,_v in _saved.items():
                if _v is not None: _g[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
