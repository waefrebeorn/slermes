'''twin for batch208:_read_spent_rotation_sidecar.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/anthropic_credentials.py'
    PY_FN = '_read_spent_rotation_sidecar'
    C_FN = 'cc208_read_sidecar_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl, tempfile, json as _j
        _root = _pl.Path(tempfile.mkdtemp())
        _src = _root / 'src.json'
        _sidecar = mod._spent_rotation_sidecar_path(_src)
        if fx.get('exists'):
            _sidecar.write_text(fx.get('sidecar_text') or '', encoding='utf-8')
        _r = mod._read_spent_rotation_sidecar(_src if fx.get('has_source') else None)
        return _j.dumps(sorted(_r), sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
