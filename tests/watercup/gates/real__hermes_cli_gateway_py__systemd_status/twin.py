'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='systemd_status'
    C_FN='cc626_systemd_status_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod.systemd_status.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        _patch('_select_systemd_scope',lambda system=False: False)
        class _P:
            def exists(self): return bool(fx.get('exists'))
        _patch('get_systemd_unit_path',lambda system=False: _P())
        _patch('get_service_name',lambda: 'hermes-gateway')
        _patch('_service_scope_label',lambda system=False: 'user')
        _patch('_systemd_cli_bits',lambda system=False: ('',' --user',''))
        _patch('_print_service_not_installed',lambda system=False: None)
        try:
            mod.systemd_status()
            return 'done'
        finally:
            for _n,_v in _saved.items():
                if _v is not None: _g[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
