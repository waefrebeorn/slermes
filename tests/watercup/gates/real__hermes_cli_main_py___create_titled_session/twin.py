'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='_create_titled_session'
    C_FN='cc474_create_titled_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _gs=__import__('hermes_cli.gateway_session_store',fromlist=['create_titled_session'])
        _o1=getattr(_gs,'create_titled_session',None)
        def _cts(title):
            if fx.get('raises'): raise RuntimeError('x')
            return fx.get('created')
        _gs.create_titled_session=_cts
        try:
            _r=mod._create_titled_session('t'); return _r if _r is not None else 'None'
        finally:
            if _o1 is not None: _gs.create_titled_session=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
