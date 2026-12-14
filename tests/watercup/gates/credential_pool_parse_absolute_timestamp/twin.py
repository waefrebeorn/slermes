'''twin for batch85:_parse_absolute_timestamp.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/credential_pool_timestamps.py'
    PY_FN = '_parse_absolute_timestamp'
    C_FN = 'cp85_parse_absolute_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import agent.credential_pool_timestamps as _ts
        return repr(_ts._parse_absolute_timestamp(fx.get('value')))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
