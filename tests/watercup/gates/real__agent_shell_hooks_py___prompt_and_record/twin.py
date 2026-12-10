'''twin for batch214:_prompt_and_record.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/shell_hooks.py'
    PY_FN = '_prompt_and_record'
    C_FN = 'cc214_prompt_record_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import builtins as _bi, types as _types, sys as _sys
        _o1 = mod._record_approval
        _recorded = []
        mod._record_approval = lambda event, command: _recorded.append((event, command))
        _o2 = _bi.input
        def _input(prompt=''):
            if fx.get('input_raises'):
                raise EOFError()
            return fx.get('answer') or ''
        _bi.input = _input
        _orig_stdin = _sys.stdin
        _sys.stdin = _types.SimpleNamespace(isatty=lambda: bool(fx.get('isatty')))
        try:
            _r = mod._prompt_and_record('pre_tool_call', 'bash', accept_hooks=bool(fx.get('accept_hooks')))
            return f"{_r}|{bool(_recorded)}"
        finally:
            mod._record_approval = _o1
            _bi.input = _o2
            _sys.stdin = _orig_stdin

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
