'''twin for batch272:_resolve_pre_update_backup_mode.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_maint.py'
    PY_FN = '_resolve_pre_update_backup_mode'
    C_FN = 'cc272_backup_mode_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy, json as _j
        _args = _types.SimpleNamespace(no_backup=bool(fx.get('no_backup')), backup=bool(fx.get('backup')))
        _o1 = getattr(mod, '_load_updates_cfg', None)
        def _load():
            if fx.get('cfg_raises'):
                raise RuntimeError('boom')
            _cfg = {}
            if 'cfg_raw' in fx:
                _cfg['pre_update_backup'] = _copy.deepcopy(fx.get('cfg_raw'))
            return _cfg
        if _o1 is not None:
            mod._load_updates_cfg = _load
        _logs = []
        class _L:
            def debug(self, fmt, *a):
                _logs.append([fmt, *[str(x) for x in a]])
            def warning(self, fmt, *a):
                _logs.append([fmt, *[repr(x) if not isinstance(x, str) else x for x in a]])
            def __getattr__(self, name):
                return lambda *a, **k: None
        _oL = getattr(mod, 'logger', None)
        mod.logger = _L()
        try:
            _r = mod._resolve_pre_update_backup_mode(_args)
            return f"{_r}|{_j.dumps(_logs, sort_keys=True, ensure_ascii=True)}"
        finally:
            if _o1 is not None:
                mod._load_updates_cfg = _o1
            if _oL is not None:
                mod.logger = _oL

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
