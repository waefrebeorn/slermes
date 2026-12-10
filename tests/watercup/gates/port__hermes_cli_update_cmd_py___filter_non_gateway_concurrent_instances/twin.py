'''twin for batch269:_filter_non_gateway_concurrent_instances.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd.py'
    PY_FN = '_filter_non_gateway_concurrent_instances'
    C_FN = 'cc269_retired_hook_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli.old_updater_main as _ou, json as _j
        _calls = []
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
                mod._filter_non_gateway_concurrent_instances([(int(a), b) for a, b in (fx.get('matches') or [])])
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
