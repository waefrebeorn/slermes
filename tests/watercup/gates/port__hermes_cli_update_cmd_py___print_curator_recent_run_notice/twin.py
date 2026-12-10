'''twin for batch275:_print_curator_recent_run_notice.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_maint.py'
    PY_FN = '_print_curator_recent_run_notice'
    C_FN = 'cc275_curator_recent_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy, builtins as _bi, json as _j
        _saved_state = []
        import agent as _agentpkg
        _o_cur = getattr(_agentpkg, 'curator', None)
        _fake_cur = _types.SimpleNamespace(
            is_enabled=lambda: bool(fx.get('enabled')),
            load_state=lambda: _copy.deepcopy(fx.get('state') or {}),
            get_interval_hours=lambda: (_ for _ in ()).throw(RuntimeError('boom')) if fx.get('interval_raises') else float(fx.get('interval_hours') or 168.0),
            save_state=lambda st: (_ for _ in ()).throw(RuntimeError('boom')) if fx.get('save_raises') else _saved_state.append(_copy.deepcopy(st)))
        _agentpkg.curator = _fake_cur
        _prints = []
        _op = _bi.print
        _bi.print = lambda *a, **k: _prints.append(' '.join(str(x) for x in a))
        _o1 = getattr(mod, '_format_time_ago', None)
        if _o1 is not None:
            mod._format_time_ago = lambda ts: fx.get('ago_render') or ''
        try:
            mod._print_curator_recent_run_notice()
            _saved = _saved_state[0] if _saved_state else None
            return f"{_j.dumps(_prints, ensure_ascii=True)}|{_j.dumps(_saved, sort_keys=True) if _saved is not None else 'None'}"
        finally:
            _bi.print = _op
            if _o1 is not None:
                mod._format_time_ago = _o1
            if _o_cur is None:
                try:
                    del _agentpkg.curator
                except Exception:
                    pass
            else:
                _agentpkg.curator = _o_cur

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
