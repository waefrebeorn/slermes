'''twin for batch177:_complete_logical.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_llm.py'
    PY_FN = '_complete_logical'
    C_FN = 'cc177_complete_logical_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import threading as _threading
        import copy as _copy
        import json as _j
        import agent.relay_runtime as _arr
        _handle = fx.get('handle')
        _host = object.__new__(_arr.RelayRuntime) if fx.get('host_is_runtime') else object()
        _cap = {}
        def _run_in_session(session, fn, *a, output=None, metadata=None, **kw):
            _cap['output'] = _copy.deepcopy(output)
            _cap['fn'] = fn
            if fx.get('close_raises'):
                raise RuntimeError('boom')
            return fx.get('popped')
        _host.run_in_session = _run_in_session
        _host.relay = object()
        _host.runtime_id = 'rt1'
        _deferred = []
        _host.defer_scope_output = lambda handle, output: _deferred.append((handle, _copy.deepcopy(output)))
        _host2 = _host
        _lease = _types.SimpleNamespace(host=_host2, session=object() if fx.get('session_present') else None)
        _turn = _types.SimpleNamespace(
            lease=_lease, logical_llm_calls={'req1': _handle if fx.get('handle_matches') else 'OTHER'},
            finalize_lock=_threading.Lock(), logical_llm_lock=_threading.Lock())
        _logical = None if fx.get('logical_none') else (_turn, _handle, 'req1')
        mod._complete_logical(_logical, outcome=fx.get('outcome') or '',
                              model_name=fx.get('model_name'), provider_name=fx.get('provider_name'),
                              response_model_name=fx.get('response_model_name'), error_class=fx.get('error_class'))
        _calls = _turn.logical_llm_calls
        if _logical is None:
            return 'none|'
        if 'output' not in _cap:
            return 'stale|'
        _popped = fx.get('popped')
        _after = 'removed:req1' if 'req1' not in _calls else 'kept'
        if fx.get('close_raises'):
            return f"{_j.dumps(_cap['output'], sort_keys=True)}|ERROR|False|kept"
        return f"{_j.dumps(_cap['output'], sort_keys=True)}|{_popped}|{bool(_deferred)}|{_after}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
