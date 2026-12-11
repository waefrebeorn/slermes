'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_guard_named_profile_under_multiplexer'
    C_FN='cc600_guard_multiplexer_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._guard_named_profile_under_multiplexer.__globals__
        _o1=_g.get('_named_profile_refused_under_multiplexer')
        if _o1 is not None: _g['_named_profile_refused_under_multiplexer']=lambda force=False: bool(fx.get('refused'))
        try:
            mod._guard_named_profile_under_multiplexer()
            return 'done'
        except SystemExit as _e:
            return f'exit:{_e.code}'
        finally:
            if _o1 is not None: _g['_named_profile_refused_under_multiplexer']=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
