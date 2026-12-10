'''twin for batch213:reset_for_tests.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/shell_hooks.py'
    PY_FN = 'reset_for_tests'
    C_FN = 'cc213_reset_for_tests_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = mod._registered
        _o2 = mod._launch_consent
        _o3 = mod._skip_logged
        _o4 = mod._process_accept
        mod._registered = set(fx.get('registered') or [])
        mod._launch_consent = set(fx.get('consent') or [])
        mod._skip_logged = set(fx.get('skip_logged') or [])
        mod._process_accept = bool(fx.get('process_accept'))
        try:
            mod.reset_for_tests()
            return f"{_j.dumps(sorted(mod._registered), sort_keys=True)}|{_j.dumps(sorted(mod._launch_consent), sort_keys=True)}|{_j.dumps(sorted(mod._skip_logged), sort_keys=True)}|{mod._process_accept}"
        finally:
            mod._registered = _o1
            mod._launch_consent = _o2
            mod._skip_logged = _o3
            mod._process_accept = _o4

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
