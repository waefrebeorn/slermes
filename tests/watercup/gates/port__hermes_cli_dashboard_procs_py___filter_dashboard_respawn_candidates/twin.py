'''twin for hermes_cli/dashboard_procs.py:_filter_dashboard_respawn_candidates.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/dashboard_procs.py"
    PY_FN = "_filter_dashboard_respawn_candidates"
    C_FN = "dp26_filter_respawn_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.dashboard_procs")
        _cands = [(c[0], c[1], c[2]) for c in (fx.get("candidates") or [])]
        _sel = mod._filter_dashboard_respawn_candidates(_cands, own_home=fx.get("own_home"))
        return ";".join("|".join(a) for a in _sel)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
