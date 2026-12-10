'''twin for batch109:summarize_shell_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/display.py'
    PY_FN = 'summarize_shell_command'
    C_FN = 'cc109_summarize_shell_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _ot = mod.t
        mod.t = lambda key, first=None, count=None: f"{first} (+{count} more)"
        try:
            return mod.summarize_shell_command(fx.get('command') or '')
        finally:
            mod.t = _ot

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
