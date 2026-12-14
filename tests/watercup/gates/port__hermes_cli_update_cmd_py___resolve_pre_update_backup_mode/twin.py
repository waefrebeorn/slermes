'''twin for batch372:_resolve_pre_update_backup_mode.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_maint.py'
    PY_FN = '_resolve_pre_update_backup_mode'
    C_FN = 'cc372_backup_mode_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import hermes_cli.update_cmd_maint as _maint
        _args = _types.SimpleNamespace(no_backup=bool(fx.get('no_backup')), backup=bool(fx.get('backup')))
        _o1 = getattr(mod, '_load_updates_cfg', None)
        _o1b = getattr(_maint, '_load_updates_cfg', None)
        _o2 = getattr(_maint, '_BACKUP_MODE_ALIASES', None)
        def _load():
            if fx.get('cfg_raises'):
                raise RuntimeError('x')
            return {'pre_update_backup': fx.get('cfg_raw')}
        if _o1 is not None:
            mod._load_updates_cfg = _load
        if _o1b is not None:
            _maint._load_updates_cfg = _load
        if _o2 is not None:
            _maint._BACKUP_MODE_ALIASES = dict(fx.get('aliases') or {})
        try:
            return _maint._resolve_pre_update_backup_mode(_args)
        finally:
            if _o1 is not None:
                mod._load_updates_cfg = _o1
            if _o1b is not None:
                _maint._load_updates_cfg = _o1b
            if _o2 is not None:
                _maint._BACKUP_MODE_ALIASES = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
