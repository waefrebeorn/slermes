'''twin for batch256:_activate_admitted_request.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_activate_admitted_request'
    C_FN = 'cc256_activate_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _Sub = type('Sub', (mod.APIServerAdapter,), {})
        _obj = _Sub.__new__(_Sub)
        _calls = []
        _o1 = getattr(mod, '_release_pending_api_work', None)
        if _o1 is not None:
            mod._release_pending_api_work = lambda adapter, reservation: _calls.append([reservation])
        _var = getattr(mod, '_api_agent_request_reservation', None)
        _tok = _var.set(fx.get('reservation')) if _var is not None else None
        try:
            _obj._activate_admitted_request()
            return _j.dumps(_calls, sort_keys=True)
        finally:
            if _var is not None and _tok is not None:
                _var.reset(_tok)
            if _o1 is not None:
                mod._release_pending_api_work = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
