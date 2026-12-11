'''twin for batch397:_unique_attachment_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db.py'
    PY_FN = '_unique_attachment_path'
    C_FN = 'cc397_unique_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from pathlib import PureWindowsPath as _PWP
        class _FP(_PWP):
            def exists(self):
                return self.name in (fx.get('existing') or [])
        _used_win = [_FP(_u) for _u in (fx.get('used') or [])]
        _r = mod._unique_attachment_path(_FP(fx.get('directory') or ''), fx.get('filename') or '', set(_used_win))
        return str(_r)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
