'''twin for batch317:_parse_reasoning_config.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_config_load.py'
    PY_FN = '_parse_reasoning_config'
    C_FN = 'cc317_parse_reasoning_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _r = mod._parse_reasoning_config(_copy.deepcopy(fx.get('effort')))
        return _j.dumps(_r, sort_keys=True) if _r is not None else 'None'

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
