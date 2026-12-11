'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='resolve_sync_base_url'
    C_FN='cc518_resolve_base_url_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        import os as _os
        _saved=_os.environ.get('HERMES_SYNC_BASE_URL')
        if fx.get('env') is None: _os.environ.pop('HERMES_SYNC_BASE_URL',None)
        else: _os.environ['HERMES_SYNC_BASE_URL']=fx.get('env')
        _cfgmod=__import__('hermes_cli.config',fromlist=['load_config'])
        _o1=getattr(_cfgmod,'load_config',None)
        def _lc():
            if fx.get('raises'): raise RuntimeError('x')
            return {'sync': {'base_url': fx.get('cfg_base')}}
        _cfgmod.load_config=_lc
        _o2=getattr(mod,'DEFAULT_SYNC_BASE_URL',None)
        if _o2 is not None: mod.DEFAULT_SYNC_BASE_URL=fx.get('default') or ''
        try:
            _r=mod.resolve_sync_base_url(); return _r if _r is not None else 'None'
        finally:
            if _saved is None: _os.environ.pop('HERMES_SYNC_BASE_URL',None)
            else: _os.environ['HERMES_SYNC_BASE_URL']=_saved
            if _o1 is not None: _cfgmod.load_config=_o1
            if _o2 is not None: mod.DEFAULT_SYNC_BASE_URL=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
