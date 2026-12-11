'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/models.py'
    PY_FN='_get_model_config_dict'
    C_FN='cc476_get_model_config_dict_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import json as _j
        _cfg=__import__('hermes_cli.config',fromlist=['load_config'])
        _o1=getattr(_cfg,'load_config',None)
        def _lc():
            if fx.get('raises'): raise RuntimeError('x')
            return {'model': fx.get('model_cfg')}
        _cfg.load_config=_lc
        try: return _j.dumps(mod._get_model_config_dict(),sort_keys=True)
        finally:
            if _o1 is not None: _cfg.load_config=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
