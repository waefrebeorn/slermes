'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='_clear_active_org_marker'
    C_FN='cc499_clear_marker_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu, sys as _sys, types as _types
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        _fake=_types.ModuleType('agent.skill_utils'); _fake.ORG_ACTIVE_MARKER=fx.get('marker_name') or '.org_active'
        _saved_mod=_sys.modules.get('agent.skill_utils'); _sys.modules['agent.skill_utils']=_fake
        _cap={'unlinked':False}
        class _Marker:
            def exists(self): return bool(fx.get('exists'))
            def unlink(self):
                if fx.get('raises'): raise OSError('x')
                _cap['unlinked']=True
        class _Root:
            def __truediv__(self,name): return _Marker()
        _o1=getattr(mod,'_org_dir',None)
        if _o1 is not None: mod._org_dir=lambda: _Root()
        try:
            mod._clear_active_org_marker()
            return str(_cap['unlinked'])
        finally:
            if _o1 is not None: mod._org_dir=_o1
            if _saved_mod is None: _sys.modules.pop('agent.skill_utils',None)
            else: _sys.modules['agent.skill_utils']=_saved_mod

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
