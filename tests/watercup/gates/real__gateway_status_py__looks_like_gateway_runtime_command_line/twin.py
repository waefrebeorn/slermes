'''twin for batch429:looks_like_gateway_runtime_command_line.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/status.py'
    PY_FN = 'looks_like_gateway_runtime_command_line'
    C_FN = 'cc429_looks_runtime_cmdline_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_gateway_command_subcommand', None)
        if _o1 is not None:
            mod._gateway_command_subcommand = lambda c: fx.get('subcommand')
        try:
            return str(mod.looks_like_gateway_runtime_command_line('x'))
        finally:
            if _o1 is not None:
                mod._gateway_command_subcommand = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
