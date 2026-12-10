'''twin for batch125:_resolve_plugin_awaitable.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_runtime.py'
    PY_FN = '_resolve_plugin_awaitable'
    C_FN = 'cc125_resolve_awaitable_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _kind = fx.get('kind') or 'plain'
        if _kind == 'plain':
            _r = mod._resolve_plugin_awaitable(_copy.deepcopy(fx.get('value')))
            return f"{_j.dumps(_r, sort_keys=True)}|"
        async def _coro():
            return _copy.deepcopy(fx.get('resolved'))
        if _kind == 'awaitable_with_loop':
            _seen = {}
            _od = mod._run_on_daemon_thread
            _oa = mod.asyncio.get_running_loop
            def _fake_run(fn, name=None):
                _seen['name'] = name
                return _copy.deepcopy(fx.get('thread_result'))
            mod._run_on_daemon_thread = _fake_run
            mod.asyncio.get_running_loop = lambda: object()
            try:
                _r = mod._resolve_plugin_awaitable(_coro())
                return f"{_j.dumps(_r, sort_keys=True)}|{_seen.get('name') or ''}"
            finally:
                mod._run_on_daemon_thread = _od
                mod.asyncio.get_running_loop = _oa
        _r = mod._resolve_plugin_awaitable(_coro())
        return f"{_j.dumps(_r, sort_keys=True)}|"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
