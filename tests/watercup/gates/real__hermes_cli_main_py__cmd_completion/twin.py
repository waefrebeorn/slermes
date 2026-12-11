'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='cmd_completion'
    C_FN='cc649_cmd_completion_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, io as _io, contextlib as _ctx
        _fake=_types.ModuleType('hermes_cli.completion')
        _fake.generate_bash=lambda parser=None: str(fx.get('script'))
        _fake.generate_zsh=lambda parser=None: str(fx.get('script'))
        _fake.generate_fish=lambda parser=None: str(fx.get('script'))
        _saved=_sys.modules.get('hermes_cli.completion'); _sys.modules['hermes_cli.completion']=_fake
        try:
            _buf=_io.StringIO()
            with _ctx.redirect_stdout(_buf):
                mod.cmd_completion(_types.SimpleNamespace(shell='bash'))
            return _buf.getvalue().strip()
        finally:
            if _saved is None: _sys.modules.pop('hermes_cli.completion',None)
            else: _sys.modules['hermes_cli.completion']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
