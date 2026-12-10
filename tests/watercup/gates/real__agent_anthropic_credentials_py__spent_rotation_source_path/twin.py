'''twin for batch207:spent_rotation_source_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/anthropic_credentials.py'
    PY_FN = 'spent_rotation_source_path'
    C_FN = 'cc207_spent_source_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, pathlib as _pl
        _o1 = mod._SINGLETON_SOURCE_PATHS
        mod._SINGLETON_SOURCE_PATHS = {k: (lambda p=_pl.Path(v): p) for k, v in (fx.get('singleton_paths') or {}).items()}
        try:
            _r = mod.spent_rotation_source_path(_copy.deepcopy(fx.get('source')))
            return 'None' if _r is None else str(_r)
        finally:
            mod._SINGLETON_SOURCE_PATHS = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
