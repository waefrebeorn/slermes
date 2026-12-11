'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='RelayAdapter.go_dormant'
    C_FN='cc527_go_dormant_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import asyncio as _asyncio, types as _types
        _obj=mod.RelayAdapter.__new__(mod.RelayAdapter)
        if fx.get('has_fn'):
            if fx.get('is_coro'):
                async def _gd():
                    if fx.get('raises'): raise RuntimeError('x')
                    return bool(fx.get('result'))
                _obj._transport=_types.SimpleNamespace(go_dormant=_gd)
            else:
                def _gd2():
                    if fx.get('raises'): raise RuntimeError('x')
                    return bool(fx.get('result'))
                _obj._transport=_types.SimpleNamespace(go_dormant=_gd2)
        else:
            _obj._transport=_types.SimpleNamespace()
        return str(_asyncio.run(_obj.go_dormant()))

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
