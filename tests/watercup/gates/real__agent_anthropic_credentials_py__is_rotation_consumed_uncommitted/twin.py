'''twin for batch207:is_rotation_consumed_uncommitted.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/anthropic_credentials.py'
    PY_FN = 'is_rotation_consumed_uncommitted'
    C_FN = 'cc207_is_rotation_spent_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = mod._fingerprint
        _o2 = mod._SPENT_ROTATION_FINGERPRINTS
        _o3 = mod._read_spent_rotation_sidecar
        mod._fingerprint = lambda secret: _copy.deepcopy(fx.get('fingerprint'))
        _fp = fx.get('fingerprint')
        mod._SPENT_ROTATION_FINGERPRINTS = {_fp: None} if (fx.get('in_memory') and _fp) else {}
        mod._read_spent_rotation_sidecar = lambda sp: ({_fp} if fx.get('in_sidecar') and _fp else set())
        try:
            return str(mod.is_rotation_consumed_uncommitted('secret'))
        finally:
            mod._fingerprint = _o1
            mod._SPENT_ROTATION_FINGERPRINTS = _o2
            mod._read_spent_rotation_sidecar = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
