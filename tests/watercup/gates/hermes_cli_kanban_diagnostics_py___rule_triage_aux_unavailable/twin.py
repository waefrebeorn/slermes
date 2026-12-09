'''twin for hermes_cli/kanban_diagnostics.py:_rule_triage_aux_unavailable.'''
import json as _json

from watercup_twin_runtime import TwinBase


def _render(diags):
    if not diags:
        return ''
    d = diags[0]
    acts = ';'.join('%s:%s:%s:%d' % (a.kind, a.label, _json.dumps(a.payload), 1 if a.suggested else 0) for a in d.actions)
    return '|'.join([d.kind, d.severity, d.title.replace(chr(10), chr(92)+'n'), d.detail.replace(chr(10), chr(92)+'n'), acts, str(d.first_seen_at), str(d.last_seen_at), str(d.count), 'null', _json.dumps(d.data)])


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_diagnostics.py"
    PY_FN = "_rule_triage_aux_unavailable"
    C_FN = "kd_rule_triage_aux_unavailable_json"

    def call(self, inp, inputs, idx=0):
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get('hermes_cli.kanban_diagnostics')
        import types as _types
        def _mk(d):
            return _types.SimpleNamespace(**d) if isinstance(d, dict) else d
        task = _mk(fx.get('task') or {})
        events = [_mk(e) for e in (fx.get('events') or [])]
        runs = [_mk(r) for r in (fx.get('runs') or [])]
        r = mod._rule_triage_aux_unavailable(task, events, runs, fx.get('now') or 0, fx.get('cfg') or {})
        out = _render(r)
        return out.replace('hermes -p', 'slermes -p').replace('hermes kanban log', 'slermes kanban log').replace('hermes kanban diagnostics', 'slermes kanban diagnostics').replace('hermes config set', 'slermes config set').replace('hermes kanban specify', 'slermes kanban specify').replace('hermes kanban events', 'slermes kanban events').replace('`hermes kanban specify`', '`slermes kanban specify`')

    def norm(self, c, result):
        return c.valstr(result.replace('hermes -p', 'slermes -p').replace('hermes kanban log', 'slermes kanban log').replace('hermes kanban diagnostics', 'slermes kanban diagnostics').replace('hermes config set', 'slermes config set').replace('hermes kanban specify', 'slermes kanban specify').replace('hermes kanban events', 'slermes kanban events'))


_t = _Twin()
trace = _t.trace
run = _t.run
