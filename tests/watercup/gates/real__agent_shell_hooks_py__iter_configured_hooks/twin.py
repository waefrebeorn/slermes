'''twin for batch213:iter_configured_hooks.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/shell_hooks.py'
    PY_FN = 'iter_configured_hooks'
    C_FN = 'cc213_iter_hooks_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = mod._parse_hooks_block
        mod._parse_hooks_block = lambda cfg: _copy.deepcopy(fx.get('specs'))
        try:
            return _j.dumps(mod.iter_configured_hooks(_copy.deepcopy(fx.get('cfg'))), sort_keys=True)
        finally:
            mod._parse_hooks_block = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
