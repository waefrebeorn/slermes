'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_run_systemctl'
    C_FN='cc613_run_systemctl_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod._run_systemctl.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        def _run(cmd,**kw):
            if fx.get('raise_fnf'): raise FileNotFoundError('systemctl')
            return _types.SimpleNamespace(returncode=0)
        _patch('subprocess',_types.SimpleNamespace(run=_run))
        _patch('_systemctl_cmd',lambda system=False: ['systemctl'])
        try:
            mod._run_systemctl(['status'])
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
