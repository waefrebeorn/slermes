'''twin for batch409:_known_top_level_keys.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/config.py'
    PY_FN = '_known_top_level_keys'
    C_FN = 'cc409_known_keys_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _o1 = getattr(mod, 'DEFAULT_CONFIG', None)
        _o2 = getattr(mod, '_EXTRA_KNOWN_ROOT_KEYS', None)
        _o3 = getattr(mod, '_OPEN_SUBKEY_TOP_LEVEL_KEYS', None)
        if _o1 is not None:
            mod.DEFAULT_CONFIG = {k: None for k in (fx.get('defaults') or [])}
        if _o2 is not None:
            mod._EXTRA_KNOWN_ROOT_KEYS = set(fx.get('extra') or [])
        if _o3 is not None:
            mod._OPEN_SUBKEY_TOP_LEVEL_KEYS = set(fx.get('open_sub') or [])
        try:
            return _j.dumps(sorted(mod._known_top_level_keys()))
        finally:
            if _o1 is not None:
                mod.DEFAULT_CONFIG = _o1
            if _o2 is not None:
                mod._EXTRA_KNOWN_ROOT_KEYS = _o2
            if _o3 is not None:
                mod._OPEN_SUBKEY_TOP_LEVEL_KEYS = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
