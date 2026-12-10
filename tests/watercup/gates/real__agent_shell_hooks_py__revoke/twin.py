'''twin for batch213:revoke.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/shell_hooks.py'
    PY_FN = 'revoke'
    C_FN = 'cc213_revoke_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j, contextlib as _cl
        _o1 = mod._locked_update_approvals
        _o2 = mod._entry_matches
        _data = _copy.deepcopy(fx.get('data') or {})
        @_cl.contextmanager
        def _locked():
            yield _data
        mod._locked_update_approvals = _locked
        _counter = [0]
        def _match(entry, event, command):
            _i = _counter[0]
            _counter[0] += 1
            return _i in (fx.get('match_idx') or [])
        mod._entry_matches = _match
        try:
            _n = mod.revoke(fx.get('command') or '')
            return f"{_n}|{_j.dumps(_data, sort_keys=True)}"
        finally:
            mod._locked_update_approvals = _o1
            mod._entry_matches = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
