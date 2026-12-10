'''twin for batch208:_append_spent_rotation_sidecar.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/anthropic_credentials.py'
    PY_FN = '_append_spent_rotation_sidecar'
    C_FN = 'cc208_append_sidecar_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl, tempfile, json as _j, copy as _copy
        _root = _pl.Path(tempfile.mkdtemp())
        _src = _root / 'src.json'
        _sidecar = mod._spent_rotation_sidecar_path(_src)
        if fx.get('existing_text') is not None:
            _sidecar.write_text(fx['existing_text'], encoding='utf-8')
        _o1 = mod._SPENT_ROTATION_MAX_TRACKED
        _o2 = mod._SPENT_ROTATION_SIDECAR_COMMENT
        mod._SPENT_ROTATION_MAX_TRACKED = int(fx.get('max_tracked') or 0)
        mod._SPENT_ROTATION_SIDECAR_COMMENT = fx.get('comment') or ''
        try:
            mod._append_spent_rotation_sidecar(_src, list(fx.get('new_fps') or []))
            return _j.dumps(_j.loads(_sidecar.read_text(encoding='utf-8')), sort_keys=True)
        finally:
            mod._SPENT_ROTATION_MAX_TRACKED = _o1
            mod._SPENT_ROTATION_SIDECAR_COMMENT = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
