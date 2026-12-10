'''twin for batch210:allowlist_entry_for.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/shell_hooks.py'
    PY_FN = 'allowlist_entry_for'
    C_FN = 'cc210_allowlist_entry_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = mod.load_allowlist
        _o2 = mod._entry_matches
        mod.load_allowlist = lambda: {'approvals': _copy.deepcopy(fx.get('approvals') or [])}
        _counter = [0]
        def _match(entry, event, command):
            _i = _counter[0]
            _counter[0] += 1
            return _i == (fx.get('match_idx') if fx.get('match_idx') is not None else -1)
        mod._entry_matches = _match
        try:
            _r = mod.allowlist_entry_for('pre_tool_call', 'bash')
            return 'None' if _r is None else _j.dumps(_r, sort_keys=True)
        finally:
            mod.load_allowlist = _o1
            mod._entry_matches = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
