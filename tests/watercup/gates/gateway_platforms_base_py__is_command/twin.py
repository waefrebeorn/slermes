'''twin for batch70:is_command.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/event.py'
    PY_FN = 'is_command'
    C_FN = 'gw70_is_command_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        obj = mod.MessageEvent.__new__(mod.MessageEvent)
        obj.text = fx.get('text')
        obj.allow_gateway_control = bool(fx.get('allow_gateway_control'))
        return obj.is_command()

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
