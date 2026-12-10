"""twin for hermes_cli/gateway.py:named_profile_served_by_running_multiplexer."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway.py'
    PY_FN = 'named_profile_served_by_running_multiplexer'
    C_FN = 'gw76_named_profile_served_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_constants as _hc
        import hermes_cli.gateway_multiplex_served as _gms
        import hermes_cli.gateway_multiplex_mode as _gmm
        from types import SimpleNamespace as _NS
        def _cur():
            if fx.get('current_raises'):
                raise RuntimeError('curfail')
            return fx.get('current_profile')
        def _root():
            if fx.get('root_raises'):
                raise RuntimeError('rootfail')
            return '/hroot'
        _sentinel = object()
        _ohost = getattr(mod, 'host_multiplexer_serving', _sentinel)
        _ocur = getattr(mod, '_current_profile_name', _sentinel)
        _oroot = _hc.get_default_hermes_root
        _olive = _gms.live_default_gateway_pid
        _orec = _gms.recorded_served_profiles
        _oexp = _gmm.explicit_multiplex_flag
        mod._current_profile_name = _cur
        _hl = fx.get('host_label')
        mod.host_multiplexer_serving = (lambda suffix: _NS(profile_label=_hl)) if _hl is not None or 'host_label' in fx else (lambda suffix: None)
        if _hl is None and 'host_label' not in fx:
            mod.host_multiplexer_serving = lambda suffix: None
        elif _hl is None:
            mod.host_multiplexer_serving = lambda suffix: None
        else:
            mod.host_multiplexer_serving = lambda suffix: _NS(profile_label=_hl)
        _hc.get_default_hermes_root = _root
        _gms.live_default_gateway_pid = lambda: fx.get('live_pid')
        _gms.recorded_served_profiles = lambda root: fx.get('recorded')
        _gmm.explicit_multiplex_flag = lambda root: fx.get('explicit_flag')
        try:
            return mod.named_profile_served_by_running_multiplexer(fx.get('profile_name'))
        finally:
            if _ocur is _sentinel:
                try:
                    del mod._current_profile_name
                except AttributeError:
                    pass
            else:
                mod._current_profile_name = _ocur
            if _ohost is _sentinel:
                try:
                    del mod.host_multiplexer_serving
                except AttributeError:
                    pass
            else:
                mod.host_multiplexer_serving = _ohost
            _hc.get_default_hermes_root = _oroot
            _gms.live_default_gateway_pid = _olive
            _gms.recorded_served_profiles = _orec
            _gmm.explicit_multiplex_flag = _oexp

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
