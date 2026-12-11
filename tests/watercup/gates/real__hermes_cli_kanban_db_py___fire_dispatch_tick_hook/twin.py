'''twin for batch427:_fire_dispatch_tick_hook.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db.py'
    PY_FN = '_fire_dispatch_tick_hook'
    C_FN = 'cc427_fire_dispatch_tick_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _cap = {}
        _o1 = getattr(mod, '_kanban_observer_consumed', None)
        if _o1 is not None:
            mod._kanban_observer_consumed = lambda ev: bool(fx.get('consumed'))
        _o2 = getattr(mod, '_hook_profile_name', None)
        if _o2 is not None:
            mod._hook_profile_name = lambda: fx.get('profile') or ''
        _o3 = getattr(mod, 'get_current_board', None)
        if _o3 is not None:
            def _gcb():
                if fx.get('board_raises'):
                    raise RuntimeError('x')
                return fx.get('current_board')
            mod.get_current_board = _gcb
        _lc = __import__('hermes_cli.lifecycle', fromlist=['invoke_hook'])
        _o4 = getattr(_lc, 'invoke_hook', None)
        def _inv(name, **kw):
            _cap.update(kw)
            _cap['name'] = name
            return []
        _lc.invoke_hook = _inv
        _fields = getattr(mod, '_TICK_ACTIVITY_FIELDS', ()) or ()
        _res = _types.SimpleNamespace(skipped_locked=bool(fx.get('skipped_locked')))
        for _f in _fields:
            setattr(_res, _f, bool(fx.get('activity')))
        try:
            mod._fire_dispatch_tick_hook(_res, board=fx.get('board'), dry_run=bool(fx.get('dry_run')))
            if not fx.get('consumed'):
                return 'SKIPPED'
            _b = _cap.get('board')
            return f"{_cap.get('outcome')}|{_b if _b is not None else 'None'}|{_cap.get('profile_name')}|{_cap.get('dry_run')}"
        finally:
            if _o1 is not None:
                mod._kanban_observer_consumed = _o1
            if _o2 is not None:
                mod._hook_profile_name = _o2
            if _o3 is not None:
                mod.get_current_board = _o3
            if _o4 is not None:
                _lc.invoke_hook = _o4

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
