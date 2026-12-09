'''twin for hermes_cli/kanban_diagnostics.py:triage_aux_status.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_diagnostics.py"
    PY_FN = "triage_aux_status"
    C_FN = "kd_triage_aux_status_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get('hermes_cli.kanban_diagnostics')
        r = mod.triage_aux_status(fx.get('config'))
        if r is None:
            return 'null'
        return '%d|%d|%d|%d' % (1 if r.get('auto_decompose') else 0, 1 if r.get('decomposer_explicit') else 0, 1 if r.get('specifier_explicit') else 0, 1 if r.get('main_model_visible') else 0)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
