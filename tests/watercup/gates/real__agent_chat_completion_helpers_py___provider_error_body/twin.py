'''twin for batch131:_provider_error_body.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/chat_completion_helpers.py'
    PY_FN = '_provider_error_body'
    C_FN = 'cc131_provider_error_body_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import copy as _copy
        import json as _j
        return _j.dumps(self._mod._provider_error_body(_copy.deepcopy(fx.get('payload')), fx.get('status_code')), sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
