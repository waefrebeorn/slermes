'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='gateway_command'
    C_FN='cc627_gateway_command_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod.gateway_command.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        _Exc=_g.get('UserSystemdUnavailableError')
        def _raise(args): raise _Exc('no dbus')
        _patch('_gateway_command_inner',_raise)
        if _g.get('print_error') is not None: _patch('print_error',lambda *a,**k: None)
        if _g.get('_print_indented') is not None: _patch('_print_indented',lambda *a,**k: None)
        try:
            mod.gateway_command([])
            return 'done'
        except SystemExit as _e:
            return f'exit:{_e.code}'
        finally:
            for _n,_v in _saved.items():
                if _v is not None: _g[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
