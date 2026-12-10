'''twin for batch373:format_token_count_compact.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'cli.py'
    PY_FN = 'format_token_count_compact'
    C_FN = 'cc373_token_count_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import agent.usage_pricing as _up
        return _up.format_token_count_compact(int(fx.get('value') or 0))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
