'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='_default_device_label'
    C_FN='cc496_device_label_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        import sys as _sys, types as _types
        _fake_sock=_types.ModuleType('socket')
        def _gh():
            if fx.get('host_raises'): raise OSError('x')
            return fx.get('hostname') or ''
        _fake_sock.gethostname=_gh
        _fake_uuid=_types.ModuleType('uuid')
        _calls={'n':0}
        def _u4():
            _calls['n']+=1
            return _types.SimpleNamespace(hex=(fx.get('suffix') if _calls['n']==1 else fx.get('uuid2')) or '')
        _fake_uuid.uuid4=_u4
        _s1=_sys.modules.get('socket'); _s2=_sys.modules.get('uuid')
        _sys.modules['socket']=_fake_sock; _sys.modules['uuid']=_fake_uuid
        try: return mod._default_device_label()
        finally:
            if _s1 is None: _sys.modules.pop('socket',None)
            else: _sys.modules['socket']=_s1
            if _s2 is None: _sys.modules.pop('uuid',None)
            else: _sys.modules['uuid']=_s2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
