'''twin for batch389:_parse_workspace_flag.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban.py'
    PY_FN = '_parse_workspace_flag'
    C_FN = 'cc389_parse_workspace_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import argparse as _ap
        _o1 = getattr(mod.os.path, 'expanduser', None)
        if _o1 is not None:
            mod.os.path.expanduser = lambda p: fx.get('expanded')
        try:
            _r = mod._parse_workspace_flag(fx.get('value'))
            return str(_r)
        except _ap.ArgumentTypeError as _e:
            return f"RAISED:{_e}"
        finally:
            if _o1 is not None:
                mod.os.path.expanduser = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
