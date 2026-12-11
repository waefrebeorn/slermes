'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/cli_status_bar_mixin.py'
    PY_FN='_fmt_stash_age'
    C_FN='cc448_fmt_stash_age_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _o_t=getattr(mod,'time',None)
        mod.time=_types.SimpleNamespace(monotonic=lambda: 1000.0+float(fx.get('secs') or 0))
        _o_fn=getattr(mod.CLIStatusBarMixin._fmt_stash_age,'__globals__',{}).get('t',None)
        _gl=mod.CLIStatusBarMixin._fmt_stash_age.__globals__
        _saved=_gl.get('t',None)
        def _t(key,**kw):
            if key=='cli.shared.just_now': return fx.get('just_now') or ''
            if key=='cli.shared.ago_seconds': return fx.get('ago_s') or ''
            if key=='cli.shared.ago_minutes': return fx.get('ago_m') or ''
            return fx.get('ago_h') or ''
        _gl['t']=_t
        try: return mod.CLIStatusBarMixin._fmt_stash_age(1000.0)
        finally:
            mod.time=_o_t
            if _saved is not None: _gl['t']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
