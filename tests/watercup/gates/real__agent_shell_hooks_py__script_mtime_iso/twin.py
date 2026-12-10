'''twin for batch210:script_mtime_iso.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/shell_hooks.py'
    PY_FN = 'script_mtime_iso'
    C_FN = 'cc210_script_mtime_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, os as _os
        _o1 = mod._command_script_path
        _o2 = _os.path.getmtime
        _o3 = mod.datetime
        mod._command_script_path = lambda command: fx.get('path')
        def _gmtime(p):
            if fx.get('mtime_raises'):
                raise OSError('gone')
            return float(fx.get('mtime') or 0)
        _os.path.getmtime = _gmtime
        class _DT:
            @staticmethod
            def fromtimestamp(mtime, tz=None):
                return _types.SimpleNamespace(isoformat=lambda: fx.get('iso') or '')
        mod.datetime = _DT
        try:
            _r = mod.script_mtime_iso('hook.sh')
            return 'None' if _r is None else str(_r)
        finally:
            mod._command_script_path = _o1
            _os.path.getmtime = _o2
            mod.datetime = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
