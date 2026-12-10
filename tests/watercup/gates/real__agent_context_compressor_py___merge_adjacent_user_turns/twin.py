'''twin for batch101:_merge_adjacent_user_turns.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/micro_compaction.py'
    PY_FN = '_merge_adjacent_user_turns'
    C_FN = 'cc101_merge_adjacent_users_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        import session_rules.turns as _turns
        _cls = None
        for _c in vars(mod).values():
            if isinstance(_c, type) and hasattr(_c, '_merge_adjacent_user_turns'):
                _cls = _c
                break
        _T = type('T101', (_cls,), {m: (lambda *a, **k: None) for m in getattr(_cls, '__abstractmethods__', ())})
        obj = object.__new__(_T)
        obj._flush_scan_cursor_invalidated = False
        _o1 = _turns.drop_stale_api_content
        _turns.drop_stale_api_content = lambda m: (m.pop('api_content', None), m.pop('codex_message_items', None))
        _saves = []
        if hasattr(mod, 'record_absorbed_message'):
            _saves.append(('record_absorbed_message', mod.record_absorbed_message))
            mod.record_absorbed_message = lambda prev, msg: None
        _res = _copy.deepcopy(fx.get('result') or [])
        try:
            _out = obj._merge_adjacent_user_turns(_res)
            return f"{_j.dumps(_out, sort_keys=True)}|cursor={obj._flush_scan_cursor_invalidated}"
        finally:
            _turns.drop_stale_api_content = _o1
            for _n, _v in _saves:
                setattr(mod, _n, _v)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
