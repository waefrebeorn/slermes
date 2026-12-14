'''twin for batch361:_write_update_incomplete_marker.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/old_updater_deps.py'
    PY_FN = '_write_update_incomplete_marker'
    C_FN = 'cc361_incomplete_marker_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli.old_updater_deps as _deps
        class _Retired(Exception):
            pass
        _o1 = getattr(mod, 'stop_historical_updater', None)
        _o2 = getattr(_deps, 'stop_historical_updater', None)
        def _stop(hook):
            raise _Retired(hook)
        if _o1 is not None:
            mod.stop_historical_updater = _stop
        if _o2 is not None:
            _deps.stop_historical_updater = _stop
        try:
            mod._write_update_incomplete_marker()
            return 'None'
        except _Retired as _e:
            return f"RAISED:{_e}"
        finally:
            if _o1 is not None:
                mod.stop_historical_updater = _o1
            if _o2 is not None:
                _deps.stop_historical_updater = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
