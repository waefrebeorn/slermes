'''twin for batch179:_reset_for_tests.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_runtime.py'
    PY_FN = '_reset_for_tests'
    C_FN = 'cc179_reset_tests_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import threading as _threading
        import copy as _copy
        import json as _j
        _o1 = mod.SESSION_COORDINATOR
        _o2 = mod.HOST_REGISTRY
        _o3 = mod._PLUGIN_CONFIGURATION
        _o4 = mod._PROFILE_KEY_CACHE
        _coord = _types.SimpleNamespace(_active_turns=_copy.deepcopy(fx.get('turns') or {}),
                                        _active_turns_lock=_threading.Lock())
        _calls = []
        def _shutdown():
            _calls.append('shutdown')
            if fx.get('shutdown_raises'):
                raise RuntimeError('boom')
        mod.SESSION_COORDINATOR = _coord
        mod.HOST_REGISTRY = _types.SimpleNamespace(shutdown_all=_shutdown)
        mod._PLUGIN_CONFIGURATION = _types.SimpleNamespace(reset_for_tests=lambda: _calls.append('plugin'))
        mod._PROFILE_KEY_CACHE = _copy.deepcopy(fx.get('cache') or {})
        try:
            mod._reset_for_tests()
            return f"{_j.dumps(_coord._active_turns, sort_keys=True)}|{bool(_calls)}|{'plugin' in _calls}|{_j.dumps(mod._PROFILE_KEY_CACHE, sort_keys=True)}"
        finally:
            mod.SESSION_COORDINATOR = _o1
            mod.HOST_REGISTRY = _o2
            mod._PLUGIN_CONFIGURATION = _o3
            mod._PROFILE_KEY_CACHE = _o4

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
