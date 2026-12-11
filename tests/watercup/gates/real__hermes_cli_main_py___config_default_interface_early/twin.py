'''twin for batch438:_config_default_interface_early.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/main.py'
    PY_FN = '_config_default_interface_early'
    C_FN = 'cc438_config_interface_early_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _cb = __import__('hermes_cli.config_backend', fromlist=['config_exists', 'read_config_doc'])
        _o1 = getattr(_cb, 'config_exists', None)
        _o2 = getattr(_cb, 'read_config_doc', None)
        def _ce(p):
            return bool(fx.get('exists'))
        def _rc(p):
            if fx.get('raises'):
                raise RuntimeError('x')
            return {'display': {'interface': fx.get('iface')}}
        _cb.config_exists = _ce
        _cb.read_config_doc = _rc
        _o_path = getattr(mod, '_early_interface_config_path', None)
        if _o_path is not None:
            mod._early_interface_config_path = lambda: 'C:/cfg.yaml'
        _o_cache = getattr(mod, '_EARLY_INTERFACE_CACHE', None)
        mod._EARLY_INTERFACE_CACHE = None
        try:
            return mod._config_default_interface_early()
        finally:
            if _o1 is not None:
                _cb.config_exists = _o1
            if _o2 is not None:
                _cb.read_config_doc = _o2
            if _o_path is not None:
                mod._early_interface_config_path = _o_path
            mod._EARLY_INTERFACE_CACHE = _o_cache

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
