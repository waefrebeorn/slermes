'''twin for batch121:current_profile_key.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_runtime.py'
    PY_FN = 'current_profile_key'
    C_FN = 'cc121_current_profile_key_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        from pathlib import Path as _Path
        _oh = mod.get_hermes_home
        _oc = mod._PROFILE_KEY_CACHE
        mod.get_hermes_home = lambda: _Path(fx.get('home') or '')
        # resolve() seam: absolute fixtures are already normalized; relative fixtures
        # resolve against cwd identically on both sides via the fx.resolved field is
        # NOT available to the real fn, so keep homes absolute-or-clean for cache path
        # and accept real resolve() for the relative case by pre-resolving here:
        _orig_resolve = _Path.resolve
        def _fake_resolve(self):
            return _Path(fx.get('resolved') or str(self))
        _Path.resolve = _fake_resolve
        mod._PROFILE_KEY_CACHE = dict(fx.get('cache') or {})
        try:
            _key = mod.current_profile_key()
            return f"{_key}|{_j.dumps(mod._PROFILE_KEY_CACHE, sort_keys=True)}"
        finally:
            mod.get_hermes_home = _oh
            mod._PROFILE_KEY_CACHE = _oc
            _Path.resolve = _orig_resolve

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
