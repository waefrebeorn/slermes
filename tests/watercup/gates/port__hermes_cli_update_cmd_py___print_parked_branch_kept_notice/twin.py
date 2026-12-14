'''twin for batch414:_print_parked_branch_kept_notice.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_git.py'
    PY_FN = '_print_parked_branch_kept_notice'
    C_FN = 'cc414_parked_kept_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import io as _io, contextlib as _ctx
        _g = mod._print_parked_branch_kept_notice.__globals__
        _o1 = _g.get('_BAR')
        if _o1 is not None:
            _g['_BAR'] = fx.get('bar') or ''
        _buf = _io.StringIO()
        try:
            with _ctx.redirect_stdout(_buf):
                mod._print_parked_branch_kept_notice(fx.get('current') or '', fx.get('target') or '', fx.get('count') or '')
        finally:
            if _o1 is not None:
                _g['_BAR'] = _o1
        return _buf.getvalue().rstrip('\n')

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
