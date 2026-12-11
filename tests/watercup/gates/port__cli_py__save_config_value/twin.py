'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cli.py'
    PY_FN='save_config_value'
    C_FN='cc787_save_config_value_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, pathlib as _pl
        _g=mod.save_config_value.__globals__
        _old=_g.get('get_hermes_home')
        _g['get_hermes_home']=lambda: _pl.Path('.')
        _key='hermes_cli.config_backend'; _oldm=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.__dict__.update(_oldm.__dict__ if _oldm is not None else {})
        class _CfgIgnored(Exception): pass
        _fake.ConfigIgnoredError=_CfgIgnored; _fake.write_config_key=lambda p,k,v: None
        _sys.modules[_key]=_fake
        try:
            _r=mod.save_config_value('a.b',1)
            return str(_r)
        finally:
            _g['get_hermes_home']=_old
            if _oldm is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_oldm

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
