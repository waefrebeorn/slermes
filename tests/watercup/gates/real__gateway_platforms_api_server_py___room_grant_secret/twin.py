'''twin for batch419:_room_grant_secret.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_room_grant_secret'
    C_FN = 'cc419_grant_secret_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _Sub = type('_Sub', (mod.APIServerAdapter,), {'connect': lambda self: None, 'disconnect': lambda self: None, 'get_chat_info': lambda self, cid: {}, 'send': lambda self, *a, **kw: None})
        _self = _Sub.__new__(_Sub)
        _o1 = getattr(mod._room_grants, '_room_grant_secret', None)
        if _o1 is not None:
            mod._room_grants._room_grant_secret = lambda self_: bytes.fromhex(fx.get('secret_hex') or '')
        try:
            return _self._room_grant_secret().hex()
        finally:
            if _o1 is not None:
                mod._room_grants._room_grant_secret = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
