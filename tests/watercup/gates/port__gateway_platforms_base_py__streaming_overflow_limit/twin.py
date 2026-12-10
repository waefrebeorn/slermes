'''twin for batch369:streaming_overflow_limit.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = 'streaming_overflow_limit'
    C_FN = 'cc369_overflow_limit_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        class _Sub(mod.BasePlatformAdapter):
            async def connect(self):
                pass
            async def disconnect(self):
                pass
            async def send(self, *a, **kw):
                pass
            def get_chat_info(self, chat_id):
                return {}
        _obj = _Sub.__new__(_Sub)
        _r = _obj.streaming_overflow_limit()
        return str(_r) if _r is not None else 'None'

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
