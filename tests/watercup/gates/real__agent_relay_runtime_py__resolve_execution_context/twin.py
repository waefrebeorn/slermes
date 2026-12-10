'''twin for batch180:resolve_execution_context.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_runtime.py'
    PY_FN = 'resolve_execution_context'
    C_FN = 'cc180_resolve_exec_ctx_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _o1 = mod.relay_instrumentation_enabled
        _o2 = mod.active_turn
        _o3 = mod.get_runtime
        _tok = mod._MANAGED_CALLBACK_DEPTH.set(fx.get('depth') or 0)
        mod.relay_instrumentation_enabled = lambda: bool(fx.get('enabled'))
        _turn = None
        if fx.get('turn_present'):
            _sess = _types.SimpleNamespace(handle=fx.get('session_handle')) if fx.get('session') else None
            if fx.get('session') == 'SESS':
                _sess = _types.SimpleNamespace(handle=fx.get('session_handle'))
            else:
                _sess = None
            _lease = _types.SimpleNamespace(live_runtime=lambda: fx.get('host'), session=_sess)
            _turn = _types.SimpleNamespace(lease=_lease, handle=fx.get('turn_handle'))
        mod.active_turn = lambda sid=None: _turn
        _runtime = None
        if fx.get('runtime_kind') == 'ok':
            _got = _types.SimpleNamespace(handle=(str(fx.get('got_session')) + '-handle')) if fx.get('got_session') else None
            _ens = _types.SimpleNamespace(handle=(str(fx.get('ensured_session')) + '-handle')) if fx.get('ensured_session') else None
            _runtime = _types.SimpleNamespace(
                managed_execution_enabled=lambda: bool(fx.get('managed')),
                get_session=lambda sid: _got, ensure_session=lambda req: _ens)
        mod.get_runtime = lambda create=True: _runtime
        try:
            _host, _sess, _handle = mod.resolve_execution_context('s1')
            if _host is None and _sess is None and _handle is None:
                return 'None|None|None'
            if fx.get('turn_present') and fx.get('host'):
                return f"HOST|SESS|{_handle}"
            _sm = fx.get('got_session') or fx.get('ensured_session')
            return f"runtime|{_sm}|{_handle}"
        finally:
            mod._MANAGED_CALLBACK_DEPTH.reset(_tok)
            mod.relay_instrumentation_enabled = _o1
            mod.active_turn = _o2
            mod.get_runtime = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
