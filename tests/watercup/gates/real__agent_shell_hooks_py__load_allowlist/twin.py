'''twin for batch212:load_allowlist.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/shell_hooks.py'
    PY_FN = 'load_allowlist'
    C_FN = 'cc212_load_allowlist_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl, tempfile, json as _j
        _root = _pl.Path(tempfile.mkdtemp())
        _f = _root / 'shell-hooks-allowlist.json'
        if fx.get('exists'):
            _f.write_text(fx.get('file_text') or '', encoding='utf-8')
        _o1 = mod.allowlist_path
        mod.allowlist_path = lambda: _f
        try:
            return _j.dumps(mod.load_allowlist(), sort_keys=True)
        finally:
            mod.allowlist_path = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
