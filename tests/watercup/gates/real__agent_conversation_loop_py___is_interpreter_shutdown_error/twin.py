'''twin for batch139:_is_interpreter_shutdown_error.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_is_interpreter_shutdown_error'
    C_FN = 'cc139_is_shutdown_error_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import agent.interpreter_shutdown as _ish
        _o1 = _ish.interpreter_shutting_down
        _ish.interpreter_shutting_down = lambda exc: bool(fx.get('shutting_down'))
        try:
            _exc = RuntimeError('x') if fx.get('is_runtime') else ValueError('x')
            return str(mod._is_interpreter_shutdown_error(_exc))
        finally:
            _ish.interpreter_shutting_down = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
