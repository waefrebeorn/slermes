'''twin for batch211:_fail_closed_block.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/shell_hooks.py'
    PY_FN = '_fail_closed_block'
    C_FN = 'cc211_fail_closed_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy, json as _j
        _spec = _types.SimpleNamespace(command=fx.get('command') or '')
        return _j.dumps(mod._fail_closed_block(_spec, fx.get('reason') or ''), sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
