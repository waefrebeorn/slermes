'''twin for batch392:_print_items.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_config.py'
    PY_FN = '_print_items'
    C_FN = 'cc392_print_items_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, io as _io, contextlib as _ctx
        _buf = _io.StringIO()
        with _ctx.redirect_stdout(_buf):
            mod._print_items(_copy.deepcopy(fx.get('items')), fx.get('label') or '', fx.get('key') or '', fx.get('fallback_key'))
        return _buf.getvalue().rstrip('\n')

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
