'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/models.py'
    PY_FN='_configured_provider_ids'
    C_FN='cc450_configured_ids_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _cfg=__import__('hermes_cli.config',fromlist=['load_config'])
        _o1=getattr(_cfg,'load_config',None)
        def _lc():
            if fx.get('raises'): raise RuntimeError('x')
            _p=fx.get('providers')
            return {'providers': { _k: {} for _k in _p}} if _p is not None else {}
        _cfg.load_config=_lc
        try: _r=sorted(mod._configured_provider_ids()); return '{'+', '.join(repr(x) for x in _r)+'}' if _r else 'set()'
        finally:
            if _o1 is not None: _cfg.load_config=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
