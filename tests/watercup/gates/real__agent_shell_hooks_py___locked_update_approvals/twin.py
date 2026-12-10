'''twin for batch214:_locked_update_approvals.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/shell_hooks.py'
    PY_FN = '_locked_update_approvals'
    C_FN = 'cc214_locked_update_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl, tempfile, json as _j, copy as _copy
        _root = _pl.Path(tempfile.mkdtemp())
        _f = _root / 'shell-hooks-allowlist.json'
        if fx.get('initial_text') is not None:
            _f.write_text(fx['initial_text'], encoding='utf-8')
        _o1 = mod.allowlist_path
        mod.allowlist_path = lambda: _f
        try:
            with mod._locked_update_approvals() as _data:
                _data.setdefault('approvals', []).append(_copy.deepcopy(fx.get('added')))
            return _j.dumps(_j.loads(_f.read_text(encoding='utf-8')), sort_keys=True)
        finally:
            mod.allowlist_path = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
