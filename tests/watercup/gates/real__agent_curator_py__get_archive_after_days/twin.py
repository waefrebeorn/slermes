'''twin for batch217:get_archive_after_days.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/curator.py'
    PY_FN = 'get_archive_after_days'
    C_FN = 'cc217_archive_after_days_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = mod._load_config
        _o2 = mod._warned_bad_values
        mod._load_config = lambda: _copy.deepcopy(fx.get('config') or {})
        mod._warned_bad_values = set(tuple(x) for x in (fx.get('warned') or []))
        try:
            _r = mod.get_archive_after_days()
            return f"{_r}|{_j.dumps(sorted([list(x) for x in mod._warned_bad_values]), sort_keys=True)}"

        finally:
            mod._load_config = _o1
            mod._warned_bad_values = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
