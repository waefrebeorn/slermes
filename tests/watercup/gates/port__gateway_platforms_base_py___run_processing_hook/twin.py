'''twin for batch235:_run_processing_hook.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = '_run_processing_hook'
    C_FN = 'cc235_run_hook_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _Sub = type('Sub', (mod.BasePlatformAdapter,), {
            'connect': lambda self: None,
            'disconnect': lambda self: None,
            'get_chat_info': lambda self, *a, **k: None,
            'send': lambda self, *a, **k: None,
        })
        _obj = _Sub.__new__(_Sub)
        import copy as _copy, json as _j, types as _types, asyncio as _asyncio
        _calls = []
        async def _hook(*a, **k):
            _calls.append([fx.get('hook_name'), *[_copy.deepcopy(x) for x in a], _copy.deepcopy(k)])
            if fx.get('hook_raises'):
                raise RuntimeError('boom')
        if fx.get('has_hook'):
            setattr(_obj, fx.get('hook_name'), _hook)
        _obj.platform = _types.SimpleNamespace(value=fx.get('platform_value') or '')
        _o1 = getattr(mod, 'sender_may_see_activity', None)
        if _o1 is not None:
            mod.sender_may_see_activity = lambda self_, ev: bool(fx.get('may_see'))
        _warns = []
        _o2 = getattr(mod, 'logger', None)
        class _L:
            def warning(self, fmt, *args):
                _warns.append([fmt, *[_copy.deepcopy(a) for a in args]])
            def __getattr__(self, name):
                return lambda *a, **k: None
        if _o2 is not None:
            mod.logger = _L()
        try:
            _args = [(_types.SimpleNamespace(marker=x) if isinstance(x, str) else x) for x in (fx.get('args') or [])]
            _render_args = fx.get('args') or []
            _asyncio.run(_obj._run_processing_hook(fx.get('hook_name'), *_args))
            _render_calls = [[fx.get('hook_name'), *_render_args]] if _calls else []
            return f"{_j.dumps(_render_calls, sort_keys=True)}|{_j.dumps(_warns, sort_keys=True)}"
        finally:
            if _o1 is not None:
                mod.sender_may_see_activity = _o1
            if _o2 is not None:
                mod.logger = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
