'''twin for batch188:drop_thinking_only_and_merge_users.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/agent_runtime_helpers.py'
    PY_FN = 'drop_thinking_only_and_merge_users'
    C_FN = 'cc188_drop_thinking_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy, json as _j
        _o1 = mod._ra
        _flags = list(fx.get('thinking_idx') or [])
        _counter = [0]
        def _isk(m, drop_codex_reasoning_items=True):
            _i = _counter[0]
            _counter[0] += 1
            return _i in _flags
        mod._ra = lambda: _types.SimpleNamespace(
            AIAgent=_types.SimpleNamespace(_is_thinking_only_assistant=staticmethod(_isk)),
            logger=_types.SimpleNamespace(debug=lambda *a, **k: None))
        _msgs = _copy.deepcopy(fx.get('messages') or [])
        try:
            _r = mod.drop_thinking_only_and_merge_users(
                _msgs, drop_codex_reasoning_items=bool(fx.get('drop_codex')),
                drop_nudge_marker=fx.get('marker'))
            return _j.dumps(_r, sort_keys=True)
        finally:
            mod._ra = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
