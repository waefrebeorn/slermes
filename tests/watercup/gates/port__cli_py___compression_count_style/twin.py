'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/cli_status_bar_mixin.py'
    PY_FN='_compression_count_style'
    C_FN='cc448_compression_style_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _o1=getattr(mod,'_threshold_style',None)
        if _o1 is not None: mod._threshold_style=lambda v,tiers,default: fx.get('style') or ''
        try: return mod.CLIStatusBarMixin._compression_count_style(3)
        finally:
            if _o1 is not None: mod._threshold_style=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
