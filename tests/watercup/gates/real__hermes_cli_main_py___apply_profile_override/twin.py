'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='_apply_profile_override'
    C_FN='cc646_apply_profile_override_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, os as _os
        _fake=_types.ModuleType('hermes_cli._parser')
        _fake.scan_profile_flag=lambda argv: (None,0,0)
        _saved=_sys.modules.get('hermes_cli._parser'); _sys.modules['hermes_cli._parser']=_fake
        _saved_home=_os.environ.get('HERMES_HOME'); _os.environ['HERMES_HOME']='C:/profiles/work'
        _g=mod._apply_profile_override.__globals__
        _saved_sys=_g.get('sys')
        if _saved_sys is not None: _g['sys']=_types.SimpleNamespace(argv=['hermes'])
        try:
            mod._apply_profile_override()
            return 'done'
        finally:
            if _saved_sys is not None: _g['sys']=_saved_sys
            if _saved_home is None: _os.environ.pop('HERMES_HOME',None)
            else: _os.environ['HERMES_HOME']=_saved_home
            if _saved is None: _sys.modules.pop('hermes_cli._parser',None)
            else: _sys.modules['hermes_cli._parser']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
