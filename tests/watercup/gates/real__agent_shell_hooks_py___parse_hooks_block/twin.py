'''twin for batch209:_parse_hooks_block.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/shell_hooks.py'
    PY_FN = '_parse_hooks_block'
    C_FN = 'cc209_parse_hooks_block_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        import hermes_cli.plugins as _pl
        _o1 = _pl.VALID_HOOKS
        _o2 = _pl.SHELL_UNSUPPORTED_HOOKS
        _o3 = mod._parse_single_entry
        _pl.VALID_HOOKS = list(fx.get('valid_hooks') or [])
        _pl.SHELL_UNSUPPORTED_HOOKS = list(fx.get('unsupported') or [])
        mod._parse_single_entry = lambda event, i, raw: _copy.deepcopy((fx.get('entry_map') or {}).get(f"{event}:{i}"))
        try:
            return _j.dumps(mod._parse_hooks_block(_copy.deepcopy(fx.get('hooks_cfg'))), sort_keys=True)
        finally:
            _pl.VALID_HOOKS = _o1
            _pl.SHELL_UNSUPPORTED_HOOKS = _o2
            mod._parse_single_entry = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
