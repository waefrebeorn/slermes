'''twin for batch405:_default_export_ignore.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/profiles.py'
    PY_FN = '_default_export_ignore'
    C_FN = 'cc405_default_export_ignore_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        from pathlib import Path as _Path
        _o1 = getattr(mod, '_non_exportable_entries', None)
        _o2 = getattr(mod, '_export_credential_entries', None)
        _o3 = getattr(mod, '_DEFAULT_EXPORT_INCLUDE_ROOT', None)
        if _o1 is not None:
            mod._non_exportable_entries = lambda directory, contents: set(fx.get('non_exportable') or [])
        if _o2 is not None:
            mod._export_credential_entries = lambda directory, contents: set(fx.get('credential') or [])
        if _o3 is not None:
            mod._DEFAULT_EXPORT_INCLUDE_ROOT = set(fx.get('include_root') or [])
        try:
            _ignore = mod._default_export_ignore(_Path(fx.get('root_dir') or ''))
            return _j.dumps(sorted(_ignore(fx.get('directory') or '', list(fx.get('contents') or []))))
        finally:
            if _o1 is not None:
                mod._non_exportable_entries = _o1
            if _o2 is not None:
                mod._export_credential_entries = _o2
            if _o3 is not None:
                mod._DEFAULT_EXPORT_INCLUDE_ROOT = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
