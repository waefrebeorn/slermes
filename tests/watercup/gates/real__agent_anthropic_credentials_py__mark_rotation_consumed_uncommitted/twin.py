'''twin for batch207:mark_rotation_consumed_uncommitted.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/anthropic_credentials.py'
    PY_FN = 'mark_rotation_consumed_uncommitted'
    C_FN = 'cc207_mark_rotation_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j, collections as _coll, pathlib as _pl
        _o1 = mod._fingerprint
        _o2 = mod._SPENT_ROTATION_FINGERPRINTS
        _o3 = mod._SPENT_ROTATION_MAX_TRACKED
        _o4 = mod._append_spent_rotation_sidecar
        _fps = list(fx.get('fingerprints') or [])
        _idx = [0]
        def _fp(secret):
            _i = _idx[0]
            _idx[0] += 1
            return _fps[_i] if _i < len(_fps) else None
        mod._fingerprint = _fp
        mod._SPENT_ROTATION_FINGERPRINTS = _coll.OrderedDict((k, None) for k in (fx.get('initial') or []))
        mod._SPENT_ROTATION_MAX_TRACKED = int(fx.get('max_tracked') or 0)
        _appended = []
        mod._append_spent_rotation_sidecar = lambda sp, fps: _appended.append(list(fps))
        try:
            _kw = {'source_path': _pl.Path('src.json')} if fx.get('has_source') else {}
            mod.mark_rotation_consumed_uncommitted(*(['s'] * len(_fps)), **_kw)
            return f"{_j.dumps(list(mod._SPENT_ROTATION_FINGERPRINTS.keys()), sort_keys=True)}|{bool(_appended)}"
        finally:
            mod._fingerprint = _o1
            mod._SPENT_ROTATION_FINGERPRINTS = _o2
            mod._SPENT_ROTATION_MAX_TRACKED = _o3
            mod._append_spent_rotation_sidecar = _o4

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
