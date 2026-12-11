'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_make_profile_prefix_middleware'
    C_FN='cc687_make_profile_prefix_middleware_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, asyncio as _asyncio, contextlib as _ctx
        _self=_types.SimpleNamespace(_resolve_request_profile=lambda req: str(fx.get('profile')),_profile_scope=lambda prof: _ctx.nullcontext())
        async def _handler(req): return 'handled|'+str(mod._api_request_profile.get())
        _oldweb=getattr(mod,'web',None); mod.web=_types.SimpleNamespace(middleware=lambda f: f)
        _mw=mod.APIServerAdapter._make_profile_prefix_middleware(_self); mod.web=_oldweb
        return _asyncio.run(_mw(_types.SimpleNamespace(),_handler))

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
