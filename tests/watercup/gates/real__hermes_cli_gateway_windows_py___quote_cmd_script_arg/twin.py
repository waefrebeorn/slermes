'''twin for batch391:_quote_cmd_script_arg.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway_windows.py'
    PY_FN = '_quote_cmd_script_arg'
    C_FN = 'cc391_quote_cmd_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        try:
            return mod._quote_cmd_script_arg(fx.get('value') or '')
        except ValueError as _e:
            return f"RAISED:{_e}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
