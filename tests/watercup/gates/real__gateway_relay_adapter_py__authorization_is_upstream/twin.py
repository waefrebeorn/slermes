'''twin for batch370:authorization_is_upstream.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'authorization_is_upstream'
    C_FN = 'cc370_auth_upstream_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            async def connect(self):
                pass
            async def disconnect(self):
                pass
            async def send(self, *a, **kw):
                pass
            def get_chat_info(self, chat_id):
                return {}
        _obj = _Sub.__new__(_Sub)
        return str(_obj.authorization_is_upstream)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
