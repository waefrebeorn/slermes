'''twin for batch271:_print_update_summary.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_maint.py'
    PY_FN = '_print_update_summary'
    C_FN = 'cc271_retired_hook_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli._old_updater as _ou, json as _j
        _calls = []
        _errname = [None]
        _o1 = getattr(_ou, '_result', None)
        _o2 = getattr(_ou, 'in_historical_update', None)
        _o3 = getattr(_ou, 'stop_for_relaunch', None)
        _ou._result = 'x' if fx.get('result_set') else None
        if _o2 is not None:
            _ou.in_historical_update = lambda: bool(fx.get('in_hist'))
        if _o3 is not None:
            _ou.stop_for_relaunch = lambda: _calls.append('stop_for_relaunch')
        try:
            try:
                mod._print_update_summary(node_failures=[], desktop_build_ok=True, pre_update_version=None)
                _err = 'None'
            except Exception as e:
                _err = f"ERROR:{type(e).__name__}"
            return f"{_j.dumps(_calls)}|{_err}"
        finally:
            _ou._result = _o1
            if _o2 is not None:
                _ou.in_historical_update = _o2
            if _o3 is not None:
                _ou.stop_for_relaunch = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
