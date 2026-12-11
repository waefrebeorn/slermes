'''twin for batch414:_print_fetch_failure.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd.py'
    PY_FN = '_print_fetch_failure'
    C_FN = 'cc414_print_fetch_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import io as _io, contextlib as _ctx
        from pathlib import Path as _Path
        _g = mod._print_fetch_failure.__globals__
        _o1 = _g.get('_checkout_rejected_by_git')
        _o2 = _g.get('_classify_fetch_failure')
        _o3 = _g.get('_damaged_checkout_message')
        if _o1 is not None:
            _g['_checkout_rejected_by_git'] = lambda stderr, git_cmd, root: bool(fx.get('damaged'))
        if _o2 is not None:
            _g['_classify_fetch_failure'] = lambda stderr: fx.get('classified') or ''
        if _o3 is not None:
            _g['_damaged_checkout_message'] = lambda root: fx.get('damaged_msg') or ''
        _buf = _io.StringIO()
        try:
            with _ctx.redirect_stdout(_buf):
                mod._print_fetch_failure(fx.get('stderr') or '', root=_Path(fx.get('root')) if fx.get('root') else None)
        finally:
            if _o1 is not None:
                _g['_checkout_rejected_by_git'] = _o1
            if _o2 is not None:
                _g['_classify_fetch_failure'] = _o2
            if _o3 is not None:
                _g['_damaged_checkout_message'] = _o3
        return _buf.getvalue().rstrip('\n')

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
