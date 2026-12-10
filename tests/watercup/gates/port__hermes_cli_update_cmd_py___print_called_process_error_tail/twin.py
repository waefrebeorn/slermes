'''twin for batch271:_print_called_process_error_tail.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd.py'
    PY_FN = '_print_called_process_error_tail'
    C_FN = 'cc271_error_tail_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import builtins as _bi, types as _types, json as _j
        _prints = []
        _op = _bi.print
        _bi.print = lambda *a, **k: _prints.append(' '.join(str(x) for x in a))
        _exc = _types.SimpleNamespace(stderr=fx.get('stderr'), stdout=fx.get('stdout'))
        try:
            mod._print_called_process_error_tail(_exc, limit=int(fx.get('limit') if fx.get('limit') is not None else 12))
            return _j.dumps(_prints)
        finally:
            _bi.print = _op

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
