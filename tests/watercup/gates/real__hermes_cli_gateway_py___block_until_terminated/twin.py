'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_block_until_terminated'
    C_FN='cc607_block_until_terminated_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod._block_until_terminated.__globals__
        _saved=_g.get('signal')
        def _pause(): raise SystemExit(143)
        _g['signal']=_types.SimpleNamespace(SIGTERM=15,signal=lambda *a,**k: None,pause=_pause)
        try:
            mod._block_until_terminated()
            return 'none'
        except SystemExit as _e:
            return f'exit:{_e.code}'
        finally:
            if _saved is not None: _g['signal']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
