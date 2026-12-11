'''twin for batch387:_save_write_approval.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_commands_mixin.py'
    PY_FN = '_save_write_approval'
    C_FN = 'cc387_save_write_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _captured = {}
        _o1 = getattr(mod, '_save', None)
        if _o1 is not None:
            def _save(key, val):
                _captured['call'] = [key, val]
                return bool(fx.get('saved'))
            mod._save = _save
        try:
            _r = mod.CLICommandsMixin._save_write_approval(object(), fx.get('subsystem') or '', bool(fx.get('enabled')))
            return f"{_j.dumps([_captured.get('call')], sort_keys=True)}|{str(_r)}"
        finally:
            if _o1 is not None:
                mod._save = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
