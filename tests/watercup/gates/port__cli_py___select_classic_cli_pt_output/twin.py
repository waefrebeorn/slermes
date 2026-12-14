'''twin for batch426:_select_classic_cli_pt_output.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_terminal_input.py'
    PY_FN = '_select_classic_cli_pt_output'
    C_FN = 'cc426_select_pt_output_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_terminal_may_leak_cpr', None)
        _o2 = getattr(mod, '_build_cpr_disabled_output', None)
        if _o1 is not None:
            mod._terminal_may_leak_cpr = lambda: bool(fx.get('may_leak'))
        if _o2 is not None:
            mod._build_cpr_disabled_output = lambda stdout: fx.get('built') or ''
        try:
            _r = mod._select_classic_cli_pt_output(object())
            return _r if _r is not None else 'None'
        finally:
            if _o1 is not None:
                mod._terminal_may_leak_cpr = _o1
            if _o2 is not None:
                mod._build_cpr_disabled_output = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
