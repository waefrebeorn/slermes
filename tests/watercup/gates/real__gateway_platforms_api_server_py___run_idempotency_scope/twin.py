'''twin for batch419:_run_idempotency_scope.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_run_idempotency_scope'
    C_FN = 'cc419_run_scope_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _Sub = type('_Sub', (mod.APIServerAdapter,), {'connect': lambda self: None, 'disconnect': lambda self: None, 'get_chat_info': lambda self, cid: {}, 'send': lambda self, *a, **kw: None})
        _self = _Sub.__new__(_Sub)
        _o1 = getattr(mod._api_runs, '_run_idempotency_scope', None)
        if _o1 is not None:
            mod._api_runs._run_idempotency_scope = lambda self_, request, _api_server=None: fx.get('scope') or ''
        try:
            return _self._run_idempotency_scope(object())
        finally:
            if _o1 is not None:
                mod._api_runs._run_idempotency_scope = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
