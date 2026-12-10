'''twin for batch138:_touch_stale_kill_activity.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/chat_completion_helpers.py'
    PY_FN = '_touch_stale_kill_activity'
    C_FN = 'cc138_touch_activity_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _msgs = []
        def _touch(msg):
            if fx.get('touch_raises'):
                raise RuntimeError('boom')
            _msgs.append(msg)
        _agent = _types.SimpleNamespace(_touch_activity=_touch)
        mod._touch_stale_kill_activity(_agent, fx.get('elapsed') or 0.0)
        return _msgs[0] if _msgs else ''

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
