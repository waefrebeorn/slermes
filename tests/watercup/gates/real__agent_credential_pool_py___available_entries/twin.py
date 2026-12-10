'''twin for batch231:_available_entries.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/credential_pool.py'
    PY_FN = '_available_entries'
    C_FN = 'cc231_available_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j, types as _types, threading as _th
        _cls = None
        for _v in vars(mod).values():
            if isinstance(_v, type) and '_available_entries' in vars(_v):
                _cls = _v
                break
        _obj = _cls.__new__(_cls)
        _obj.provider = fx.get('provider') or ''
        _obj._lock = _th.Lock()
        def _mk(e):
            _ns = _types.SimpleNamespace()
            for _k, _v in (e or {}).items():
                setattr(_ns, _k, _v)
            return _ns
        _obj._entries = [_mk(e) for e in (fx.get('entries') or [])]
        _obj._is_sole_credential = lambda: bool(fx.get('sole'))
        _obj._resync_stale_entry = lambda entry: entry if not (fx.get('resync_map') or {}).get(entry.id) else _mk({**vars(entry), 'last_status': 'ok'})
        _obj._codex_probe_needs_grant = lambda entry: bool((fx.get('probe_map') or {}).get(entry.id))
        _obj._codex_quota_restored_upstream = lambda entry: bool((fx.get('quota_map') or {}).get(entry.id))
        _obj._entry_needs_refresh = lambda entry: bool((fx.get('needs_refresh_map') or {}).get(entry.id))
        def _refresh_entry(entry, force=False):
            _r = (fx.get('refresh_map') or {}).get(entry.id)
            if _r is None:
                return None
            _ns = _mk({**vars(entry), **_r})
            _obj._entries = [_ns if x.id == entry.id else x for x in _obj._entries]
            return _ns
        _obj._refresh_entry = _refresh_entry
        def _find(pred):
            _fid = None
            for _e in _obj._entries:
                if pred(_e):
                    return _e
            return None
        _orig_find_map = fx.get('find_map') or {}
        def _find2(pred):
            _hit = _find(pred)
            return _hit
        _obj._find = _find2
        _persist_calls = []
        def _adopt(entry, persist=True, **kw):
            _ns = _mk({**vars(entry), **kw})
            _obj._entries = [_ns if x.id == entry.id else x for x in _obj._entries]
            return _ns
        _obj._adopt = _adopt
        _obj._persist = lambda removed_ids=None: _persist_calls.append(['persist', list(removed_ids or [])])
        _saved = {}
        _saved['manual'] = getattr(mod, '_is_manual_source', None)
        _saved['cooldown'] = getattr(mod, 'model_cooldown_until', None)
        _saved['exhausted'] = getattr(mod, '_exhausted_until', None)
        _saved['mark_ok'] = getattr(mod, '_MARK_OK', None)
        _saved['time'] = getattr(mod, 'time', None)
        _saved['logger'] = getattr(mod, 'logger', None)
        _saved['singleton'] = getattr(mod, '_TOKENS_SINGLETON_PROVIDERS', None)
        _saved['authmod'] = getattr(mod, 'auth_mod', None)
        if _saved['manual'] is not None:
            mod._is_manual_source = lambda s: bool((fx.get('manual_map') or {}).get(s))
        if _saved['cooldown'] is not None:
            mod.model_cooldown_until = lambda entry, model=None: (fx.get('cooldown_map') or {}).get(entry.id)
        if _saved['exhausted'] is not None:
            mod._exhausted_until = lambda entry, sole_credential=False: (fx.get('exhausted_map') or {}).get(entry.id)
        if _saved['mark_ok'] is not None:
            mod._MARK_OK = _copy.deepcopy(fx.get('mark_ok') or {})
        _warns = []
        class _L:
            def warning(self, fmt, *args):
                _warns.append([fmt, *[f"{a:.1f}" if isinstance(a, float) and 'age=' in fmt else a for a in args]])
            def __getattr__(self, name):
                return lambda *a, **k: None
        if _saved['logger'] is not None:
            mod.logger = _L()
        if _saved['time'] is not None:
            mod.time = _types.SimpleNamespace(time=lambda: float(fx.get('now') or 0))
        if _saved['singleton'] is not None:
            mod._TOKENS_SINGLETON_PROVIDERS = {fx.get('provider')} if fx.get('singleton') else set()
        if _saved['authmod'] is not None:
            _saved['pip'] = getattr(_saved['authmod'], 'pool_is_per_profile', None)
            _saved['authmod'].pool_is_per_profile = lambda provider: bool(fx.get('per_profile'))
        _orig_find = _cls._find if hasattr(_cls, '_find') else None
        try:
            _avail, _pend = _cls._available_entries(
                _obj, clear_expired=bool(fx.get('clear_expired')),
                refresh=bool(fx.get('refresh')), model=fx.get('model'))
            return f"{_j.dumps([[e.id for e in _avail], [e.id for e in _pend]])}|{_j.dumps(_persist_calls)}|{_j.dumps(_warns)}"
        finally:
            if _saved['manual'] is not None:
                mod._is_manual_source = _saved['manual']
            if _saved['cooldown'] is not None:
                mod.model_cooldown_until = _saved['cooldown']
            if _saved['exhausted'] is not None:
                mod._exhausted_until = _saved['exhausted']
            if _saved['mark_ok'] is not None:
                mod._MARK_OK = _saved['mark_ok']
            if _saved['logger'] is not None:
                mod.logger = _saved['logger']
            if _saved['time'] is not None:
                mod.time = _saved['time']
            if _saved['singleton'] is not None:
                mod._TOKENS_SINGLETON_PROVIDERS = _saved['singleton']
            if _saved['authmod'] is not None and _saved.get('pip') is not None:
                _saved['authmod'].pool_is_per_profile = _saved['pip']

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
