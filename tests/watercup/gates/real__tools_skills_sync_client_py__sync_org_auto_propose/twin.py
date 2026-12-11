'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='sync_org_auto_propose'
    C_FN='cc516_org_auto_propose_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu, os as _os
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        _cfgmod=__import__('hermes_cli.config',fromlist=['load_config'])
        _o_cfg=getattr(_cfgmod,'load_config',None)
        def _lc():
            if fx.get('raises'): raise RuntimeError('x')
            return {'sync': {'default_opt_in': fx.get('cfg'),'org_auto_propose': fx.get('cfg')}}
        _cfgmod.load_config=_lc
        _saved=_os.environ.get('HERMES_SYNC_ORG_AUTO_PROPOSE')
        if fx.get('env') is None: _os.environ.pop('HERMES_SYNC_ORG_AUTO_PROPOSE',None)
        else: _os.environ['HERMES_SYNC_ORG_AUTO_PROPOSE']=fx.get('env')
        try: return str(mod.sync_org_auto_propose())
        finally:
            if _saved is None: _os.environ.pop('HERMES_SYNC_ORG_AUTO_PROPOSE',None)
            else: _os.environ['HERMES_SYNC_ORG_AUTO_PROPOSE']=_saved
            if _o_cfg is not None: _cfgmod.load_config=_o_cfg

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
