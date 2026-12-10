'''twin for batch245:_read_packed_ref.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/main.py'
    PY_FN = '_read_packed_ref'
    C_FN = 'cc245_read_packed_ref_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl
        _dir = _pl.Path(fx.get('common_dir') or '')
        _dir.mkdir(parents=True, exist_ok=True)
        _f = _dir / 'packed-refs'
        if fx.get('packed_text') is None:
            _f.unlink(missing_ok=True)
        else:
            _f.write_text(fx.get('packed_text'), encoding='utf-8')
        _r = mod._read_packed_ref(_dir, fx.get('ref') or '')
        return str(_r) if _r is not None else 'None'

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
