'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_escalate_wedged_gateway'
    C_FN='cc609_escalate_wedged_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _fake=_types.ModuleType('gateway.status')
        _fake.get_process_start_time=lambda pid: None
        _saved=_sys.modules.get('gateway.status'); _sys.modules['gateway.status']=_fake
        _g=mod._escalate_wedged_gateway.__globals__
        _saved2={}
        def _patch(name,val):
            _saved2[name]=_g.get(name); _g[name]=val
        def _term(pid,force=False,expected_start_time=None): raise ProcessLookupError('gone')
        _patch('terminate_pid',_term)
        _patch('_wait_for_pid_exit',lambda pid,timeout,on_progress=None: bool(fx.get('exited')))
        try: return str(mod._escalate_wedged_gateway(4242))
        finally:
            for _n,_v in _saved2.items():
                if _v is not None: _g[_n]=_v
            if _saved is None: _sys.modules.pop('gateway.status',None)
            else: _sys.modules['gateway.status']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
