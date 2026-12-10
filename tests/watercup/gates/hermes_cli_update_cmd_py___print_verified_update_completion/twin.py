'''twin for batch276:_print_verified_update_completion.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_maint.py'
    PY_FN = '_print_verified_update_completion'
    C_FN = 'cc276_verified_completion_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os, builtins as _bi, types as _types, json as _j
        import hermes_cli.update_cmd as _uc
        _info = _types.SimpleNamespace(sqlite_version_string=fx.get('sqlite_version') or '') if fx.get('probe_info_present') else None
        _o1 = getattr(_uc, '_post_update_sqlite_runtime_status', None)
        if _o1 is not None:
            _uc._post_update_sqlite_runtime_status = lambda: (bool(fx.get('probe_ok')), _info)
        _o_bhs = getattr(_uc, '_branch_head_suffix', None)
        if _o_bhs is not None:
            _uc._branch_head_suffix = lambda: fx.get('suffix') or ''
        _o_m = getattr(mod, '_m', None)
        if _o_m is not None:
            mod._m = lambda: _types.SimpleNamespace(_is_windows=lambda: bool(fx.get('is_windows')))
        _had = 'HERMES_ACTION_ID' in _os.environ
        _old = _os.environ.get('HERMES_ACTION_ID')
        if fx.get('action_id') is None:
            _os.environ.pop('HERMES_ACTION_ID', None)
        else:
            _os.environ['HERMES_ACTION_ID'] = fx.get('action_id')
        _prints = []
        _op = _bi.print
        _bi.print = lambda *a, **k: _prints.append(' '.join(str(x) for x in a))
        _logs = []
        class _L:
            def debug(self, fmt, *a, **k):
                _logs.append([fmt])
            def __getattr__(self, name):
                return lambda *a, **k: None
        _oL = getattr(mod, 'logger', None)
        mod.logger = _L()
        try:
            _r = mod._print_verified_update_completion(fx.get('message') or '')
            return f"{_r}|{_j.dumps(_prints, ensure_ascii=True)}|{_j.dumps(_logs, sort_keys=True)}"
        finally:
            if _o1 is not None:
                _uc._post_update_sqlite_runtime_status = _o1
            if _o_bhs is not None:
                _uc._branch_head_suffix = _o_bhs
            if _o_m is not None:
                mod._m = _o_m
            if _had:
                _os.environ['HERMES_ACTION_ID'] = _old
            else:
                _os.environ.pop('HERMES_ACTION_ID', None)
            _bi.print = _op
            if _oL is not None:
                mod.logger = _oL

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
