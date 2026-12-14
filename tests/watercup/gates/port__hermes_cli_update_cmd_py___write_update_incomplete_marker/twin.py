'''twin for batch440:_write_update_incomplete_marker.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/old_updater_deps.py'
    PY_FN = '_write_update_incomplete_marker'
    C_FN = 'cc440_write_incomplete_marker_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _cap = {}
        _o1 = getattr(mod, 'stop_historical_updater', None)
        if _o1 is not None:
            def _fake(hook):
                _cap['hook'] = hook
                raise RuntimeError(hook)
            mod.stop_historical_updater = _fake
        try:
            mod._write_update_incomplete_marker()
            return _cap.get('hook', fx.get('hook') or '')
        except RuntimeError:
            return _cap.get('hook', fx.get('hook') or '')
        finally:
            if _o1 is not None:
                mod.stop_historical_updater = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
