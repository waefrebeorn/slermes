'''twin for batch175:_relay_operation_name.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_llm.py'
    PY_FN = '_relay_operation_name'
    C_FN = 'cc175_operation_name_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = mod._api_mode
        _o2 = mod._RELAY_PROTOCOL_BY_API_MODE
        mod._api_mode = lambda metadata: fx.get('api_mode')
        mod._RELAY_PROTOCOL_BY_API_MODE = _copy.deepcopy(fx.get('protocol_map') or {})
        try:
            return str(mod._relay_operation_name(fx.get('provider_name'), {}))
        finally:
            mod._api_mode = _o1
            mod._RELAY_PROTOCOL_BY_API_MODE = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
