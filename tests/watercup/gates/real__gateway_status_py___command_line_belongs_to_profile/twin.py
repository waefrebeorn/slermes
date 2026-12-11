'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='_command_line_belongs_to_profile'
    C_FN='cc544_cmdline_belongs_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _saved={}
        def _patch(name,val):
            _saved[name]=getattr(mod,name,None); setattr(mod,name,val)
        _patch('_profile_name_for_home',lambda home: fx.get('profile_name'))
        _patch('profile_flag_value',lambda command: fx.get('flag_value'))
        _patch('command_line_names_hermes_home',lambda command_lc,home_lc: bool(fx.get('names_home')))
        _patch('hermes_home_assignments',lambda command_lc: ['HERMES_HOME=x'] if fx.get('has_assignments') else [])
        try: return str(mod._command_line_belongs_to_profile('cmd -p work','C:/home1'))
        finally:
            for _n,_v in _saved.items():
                if _v is not None: setattr(mod,_n,_v)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
