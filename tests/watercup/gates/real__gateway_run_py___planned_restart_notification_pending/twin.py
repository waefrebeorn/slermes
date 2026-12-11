'''twin for batch410:_planned_restart_notification_pending.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/run.py'
    PY_FN = '_planned_restart_notification_pending'
    C_FN = 'cc410_planned_pending_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _o1 = getattr(mod, '_planned_restart_notification_path', None)
        if _o1 is not None:
            mod._planned_restart_notification_path = lambda: _types.SimpleNamespace(exists=lambda: bool(fx.get('exists')))
        try:
            return str(mod._planned_restart_notification_pending())
        finally:
            if _o1 is not None:
                mod._planned_restart_notification_path = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
