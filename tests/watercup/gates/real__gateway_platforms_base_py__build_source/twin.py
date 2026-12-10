'''twin for batch237:build_source.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = 'build_source'
    C_FN = 'cc237_build_source_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j, types as _types, dataclasses as _dc
        import gateway.bot_loop_guard as _blg
        _Sub = type('Sub', (mod.BasePlatformAdapter,), {
            'connect': lambda self: None,
            'disconnect': lambda self: None,
            'get_chat_info': lambda self, *a, **k: None,
            'send': lambda self, *a, **k: None,
        })
        _obj = _Sub.__new__(_Sub)
        try:
            _obj.platform = mod.Platform(fx.get('platform_value') or '')
        except Exception:
            _obj.platform = _types.SimpleNamespace(value=fx.get('platform_value') or '')
        _obj._owner_profile = fx.get('owner_profile')
        _obj.config = None
        if fx.get('has_runner'):
            _kind = fx.get('runner_kind') or 'value'
            def _resolve(source, adapter_profile=None):
                if _kind == 'reject':
                    from gateway.profile_routing import ProfileRouteRejected
                    _e = ProfileRouteRejected.__new__(ProfileRouteRejected)
                    _e.profile = fx.get('rejected_profile')
                    raise _e
                if _kind == 'raises':
                    raise RuntimeError('boom')
                return fx.get('runner_profile')
            _obj.gateway_runner = _types.SimpleNamespace(_profile_name_for_source=_resolve)
        else:
            _obj.gateway_runner = None
        _o1 = getattr(_blg, 'configured_bot_user', None)
        if _o1 is not None:
            _blg.configured_bot_user = lambda cfg, uid: _copy.deepcopy(fx.get('bot_user'))
        try:
            _args = _copy.deepcopy(fx.get('args') or {})
            _src = _obj.build_source(**_args)
            _fields = {f.name: getattr(_src, f.name) for f in _dc.fields(_src)}
            _fields['platform'] = f"Platform.{_src.platform.name}" if hasattr(_src.platform, 'name') else str(_src.platform)
            _fields['_rejected_route_profile'] = getattr(_src, '_rejected_route_profile', None)
            _fields['_transport_set'] = getattr(_src, '_transport_adapter_ref', None) is not None
            _fields.pop('_transport_adapter_ref', None)
            return _j.dumps(_fields, sort_keys=True, default=str)
        finally:
            if _o1 is not None:
                _blg.configured_bot_user = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
