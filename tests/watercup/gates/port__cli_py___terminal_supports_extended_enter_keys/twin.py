'''twin for batch415:_terminal_supports_extended_enter_keys.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_terminal_input.py'
    PY_FN = '_terminal_supports_extended_enter_keys'
    C_FN = 'cc415_extended_enter_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        return str(mod._terminal_supports_extended_enter_keys(_copy.deepcopy(fx.get('env') or {})))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
