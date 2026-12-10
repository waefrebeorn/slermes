'''twin for batch145:_moa_reference_metrics_for_hook.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_moa_reference_metrics_for_hook'
    C_FN = 'cc145_moa_metrics_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import json as _j
        _kind = fx.get('getter')
        if _kind == 'value':
            _client = _types.SimpleNamespace(last_reference_metrics=lambda: _j.loads(_j.dumps(fx.get('value'))))
        elif _kind == 'raises':
            def _boom():
                raise RuntimeError('boom')
            _client = _types.SimpleNamespace(last_reference_metrics=_boom)
        elif _kind == 'noncallable':
            _client = _types.SimpleNamespace(last_reference_metrics=42)
        else:
            _client = _types.SimpleNamespace()
        _agent = _types.SimpleNamespace(client=_client)
        _r = mod._moa_reference_metrics_for_hook(_agent)
        return 'None' if _r is None else _j.dumps(_r, sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
