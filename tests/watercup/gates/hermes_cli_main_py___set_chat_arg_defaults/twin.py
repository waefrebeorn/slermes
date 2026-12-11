'''twin for batch441:_set_chat_arg_defaults.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/main.py'
    PY_FN = '_set_chat_arg_defaults'
    C_FN = 'cc441_set_chat_defaults_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _args=_types.SimpleNamespace()
        for _a in (fx.get('present') or []):
            setattr(_args,_a,'preset')
        mod._set_chat_arg_defaults(_args)
        _filled=[]
        for _a in ("query","model","provider","toolsets","verbose","resume","continue_last","worktree"):
            if getattr(_args,_a,None)!='preset':
                _filled.append(_a)
        return ','.join(_filled)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
