'''twin for batch409:_explicit_config_paths.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/config.py'
    PY_FN = '_explicit_config_paths'
    C_FN = 'cc409_explicit_paths_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _paths = mod._explicit_config_paths(_copy.deepcopy(fx.get('config') or {}))
        return ', '.join('/'.join(p) for p in sorted(_paths))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
