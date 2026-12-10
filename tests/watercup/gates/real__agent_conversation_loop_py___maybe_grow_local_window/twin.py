'''twin for batch148:_maybe_grow_local_window.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_maybe_grow_local_window'
    C_FN = 'cc148_maybe_grow_window_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import hermes_cli.local_runtime.growth as _gr
        _o1 = _gr.maybe_grow_window
        def _fake(model, base_url='', session_tokens=0, current_window=0):
            if fx.get('raises'):
                raise RuntimeError('boom')
            return fx.get('grown')
        _gr.maybe_grow_window = _fake
        try:
            _agent = _types.SimpleNamespace(provider=fx.get('provider'), base_url=fx.get('base_url'), model='m1')
            _comp = _types.SimpleNamespace(context_length=fx.get('context_length'))
            _r = mod._maybe_grow_local_window(_agent, _comp, fx.get('request_tokens'))
            return str(_r)
        finally:
            _gr.maybe_grow_window = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
