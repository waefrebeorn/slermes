'''twin for batch217:load_state.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/curator.py'
    PY_FN = 'load_state'
    C_FN = 'cc217_load_state_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl, tempfile, json as _j
        _root = _pl.Path(tempfile.mkdtemp())
        _f = _root / 'curator-state.json'
        if fx.get('exists'):
            _f.write_text(fx.get('state_text') or '', encoding='utf-8')
        _o1 = mod._state_file
        mod._state_file = lambda: _f
        try:
            return _j.dumps(mod.load_state(), sort_keys=True)
        finally:
            mod._state_file = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
