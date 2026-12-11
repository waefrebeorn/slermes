'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_probe_launchd_service_running'
    C_FN='cc601_probe_launchd_running_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._probe_launchd_service_running.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        class _P:
            def exists(self): return bool(fx.get('exists'))
        _patch('get_launchd_plist_path',lambda: _P())
        _patch('get_launchd_label',lambda: 'lbl')
        _patch('_launchctl_label_supervising_process',lambda label: bool(fx.get('supervising')))
        try: return str(mod._probe_launchd_service_running())
        finally:
            for _n,_v in _saved.items():
                if _v is not None: _g[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
