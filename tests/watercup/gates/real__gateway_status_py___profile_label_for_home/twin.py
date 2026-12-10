'''twin for batch312:_profile_label_for_home.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/status.py'
    PY_FN = '_profile_label_for_home'
    C_FN = 'cc312_profile_label_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_constants as _hc, types as _types, json as _j
        _o = {}
        _o['re'] = getattr(_hc, 'PROFILE_ID_RE', None)
        if _o['re'] is not None:
            _hc.PROFILE_ID_RE = _types.SimpleNamespace(match=lambda s: bool(fx.get('profile_id_ok')))
        _o['root'] = getattr(_hc, 'get_default_hermes_root', None)
        if _o['root'] is not None:
            _hc.get_default_hermes_root = lambda: fx.get('home') or ''
        _o['same'] = getattr(mod, '_same_hermes_home', None)
        if _o['same'] is not None:
            mod._same_hermes_home = lambda a, b: bool(fx.get('is_default'))
        _o['plat'] = getattr(mod, '_get_platform_default_hermes_home', None)
        if _o['plat'] is not None:
            mod._get_platform_default_hermes_home = lambda: fx.get('home') or ''
        try:
            _r = mod._profile_label_for_home(fx.get('home') or '')
            return str(_r) if _r is not None else 'None'
        finally:
            if _o.get('re') is not None:
                _hc.PROFILE_ID_RE = _o['re']
            if _o.get('root') is not None:
                _hc.get_default_hermes_root = _o['root']
            if _o.get('same') is not None:
                mod._same_hermes_home = _o['same']
            if _o.get('plat') is not None:
                mod._get_platform_default_hermes_home = _o['plat']

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
