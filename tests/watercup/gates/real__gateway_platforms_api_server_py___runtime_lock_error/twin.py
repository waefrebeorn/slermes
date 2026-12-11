'''twin for batch439:_runtime_lock_error.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_runtime_lock_error'
    C_FN = 'cc439_runtime_lock_error_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _Sub = type('_Sub', (mod.APIServerAdapter,), {'connect': lambda self: None, 'disconnect': lambda self: None, 'get_chat_info': lambda self, cid: {}, 'send': lambda self, *a, **kw: None})
        _self = _Sub.__new__(_Sub)
        _o1 = getattr(mod.APIServerAdapter, '_requested_ids', None)
        if _o1 is not None:
            mod.APIServerAdapter._requested_ids = lambda self, req: (fx.get('model') or '', fx.get('provider') or '')
        _o2 = getattr(mod, '_error_response', None)
        if _o2 is not None:
            mod._error_response = lambda msg, status, code=None: ('ERR', status, code, msg)
        _rr = {'require_model_lock': bool(fx.get('require')), 'requested': {}, 'route': fx.get('route'), 'route_source': fx.get('route_source')}
        try:
            _r = _self._runtime_lock_error(_rr)
            if _r is None:
                return 'None'
            return f"{_r[0]}|{_r[1]}|{_r[2]}|{_r[3]}"
        finally:
            if _o1 is not None:
                mod.APIServerAdapter._requested_ids = _o1
            if _o2 is not None:
                mod._error_response = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
