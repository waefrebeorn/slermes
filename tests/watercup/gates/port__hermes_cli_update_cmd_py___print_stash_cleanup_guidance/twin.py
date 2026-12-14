'''twin for batch414:_print_stash_cleanup_guidance.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_stash.py'
    PY_FN = '_print_stash_cleanup_guidance'
    C_FN = 'cc414_stash_guidance_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import io as _io, contextlib as _ctx
        _buf = _io.StringIO()
        with _ctx.redirect_stdout(_buf):
            mod._print_stash_cleanup_guidance(fx.get('stash_ref') or '', fx.get('selector'))
        return _buf.getvalue().rstrip('\n')

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
