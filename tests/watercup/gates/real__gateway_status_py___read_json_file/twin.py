'''twin for batch311:_read_json_file.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/status.py'
    PY_FN = '_read_json_file'
    C_FN = 'cc311_read_json_file_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl, json as _j
        _root = _pl.Path('C:/Users/eman5/AppData/Local/hermes/cache/scratch/status311')
        _root.mkdir(parents=True, exist_ok=True)
        _p = _root / 'state.json'
        if fx.get('text') is None:
            _p.unlink(missing_ok=True)
        else:
            _p.write_text(fx.get('text'), encoding='utf-8')
        _r = mod._read_json_file(_p, bare_pid_ok=bool(fx.get('bare_pid_ok')))
        return _j.dumps(_r, sort_keys=True) if _r is not None else 'None'

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
