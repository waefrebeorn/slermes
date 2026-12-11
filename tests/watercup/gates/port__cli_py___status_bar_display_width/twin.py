'''twin for batch435:_status_bar_display_width.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/cli_status_bar_mixin.py'
    PY_FN = '_status_bar_display_width'
    C_FN = 'cc435_status_bar_width_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import prompt_toolkit.utils as _ptu
        _o1 = getattr(_ptu, 'get_cwidth', None)
        if _o1 is not None:
            _ptu.get_cwidth = lambda s: int(fx.get('width') or 0)
        try:
            return str(mod.CLIStatusBarMixin._status_bar_display_width(fx.get('text') or ''))
        finally:
            if _o1 is not None:
                _ptu.get_cwidth = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
