'''twin for batch433:cleanup_stale_async_clients.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/auxiliary_client.py'
    PY_FN = 'cleanup_stale_async_clients'
    C_FN = 'cc433_cleanup_stale_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, threading as _th
        _closed = []
        class _Loop:
            def __init__(self, c):
                self._c = c
            def is_closed(self):
                return self._c
        _cache = {}
        for _k in (fx.get('closed_keys') or []):
            _cache[_k] = (object(), None, _Loop(True))
        _cache['live'] = (object(), None, _Loop(False))
        _cache['noloop'] = (object(), None, None)
        _o1 = getattr(mod, '_client_cache', None)
        _o2 = getattr(mod, '_client_cache_lock', None)
        _o3 = getattr(mod, '_close_cached_client', None)
        mod._client_cache = _cache
        mod._client_cache_lock = _th.Lock()
        def _close(client, close_async=False):
            for _k, _e in list(_cache.items()):
                if _e[0] is client:
                    _closed.append(_k)
        if _o3 is not None:
            mod._close_cached_client = _close
        _before = set(_cache.keys())
        try:
            mod.cleanup_stale_async_clients()
            _gone = sorted(_before - set(_cache.keys()))
            return str(_gone)
        finally:
            if _o1 is not None:
                mod._client_cache = _o1
            if _o2 is not None:
                mod._client_cache_lock = _o2
            if _o3 is not None:
                mod._close_cached_client = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
