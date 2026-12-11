'''twin for batch419:_room_grant_claims.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_room_grant_claims'
    C_FN = 'cc419_grant_claims_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _Sub = type('_Sub', (mod.APIServerAdapter,), {'connect': lambda self: None, 'disconnect': lambda self: None, 'get_chat_info': lambda self, cid: {}, 'send': lambda self, *a, **kw: None})
        _self = _Sub.__new__(_Sub)
        _o1 = getattr(mod._room_grants, '_room_grant_claims', None)
        if _o1 is not None:
            def _claims(self_, request, *, permission):
                if fx.get('raises'):
                    raise RuntimeError('x')
                return _copy.deepcopy(fx.get('claims') or {})
            mod._room_grants._room_grant_claims = _claims
        try:
            return _j.dumps(_self._room_grant_claims(object(), permission='read'), sort_keys=True)
        except RuntimeError as _e:
            return f"RAISED:{_e}"
        finally:
            if _o1 is not None:
                mod._room_grants._room_grant_claims = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
