'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='_sync_config_bool'
    C_FN='cc502_config_bool_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        import os as _os
        _saved=_os.environ.get('HERMES_SYNC_TEST_KNOB')
        if fx.get('env') is None: _os.environ.pop('HERMES_SYNC_TEST_KNOB',None)
        else: _os.environ['HERMES_SYNC_TEST_KNOB']=fx.get('env')
        _cfgmod=__import__('hermes_cli.config',fromlist=['load_config'])
        _o1=getattr(_cfgmod,'load_config',None)
        def _lc():
            if fx.get('raises'): raise RuntimeError('x')
            return {'sync': {'enabled': fx.get('cfg'),'knob': fx.get('cfg')}}
        _cfgmod.load_config=_lc
        try: return str(mod._sync_config_bool('HERMES_SYNC_TEST_KNOB','knob',default=bool(fx.get('default'))))
        finally:
            if _saved is None: _os.environ.pop('HERMES_SYNC_TEST_KNOB',None)
            else: _os.environ['HERMES_SYNC_TEST_KNOB']=_saved
            if _o1 is not None: _cfgmod.load_config=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
