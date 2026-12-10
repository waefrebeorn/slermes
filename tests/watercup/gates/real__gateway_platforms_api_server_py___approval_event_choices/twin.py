'''twin for gateway/platforms/api_server.py:_approval_event_choices.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_approval_event_choices'
    C_FN = 'as79_approval_choices_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import json as _j
        return _j.dumps(self._mod._approval_event_choices(
            smart_denied=bool(fx.get('smart_denied')), allow_session=bool(fx.get('allow_session')),
            allow_permanent=bool(fx.get('allow_permanent'))))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
