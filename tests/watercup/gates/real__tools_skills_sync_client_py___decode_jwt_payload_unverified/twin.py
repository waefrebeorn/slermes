'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/skills_sync.py'
    PY_FN='_decode_jwt_payload_unverified'
    C_FN='cc496_jwt_decode_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import importlib.util as _ilu
        _spec=_ilu.spec_from_file_location('ssc_mod','C:/Users/eman5/slermes/slermes/tools/skills_sync_client.py')
        mod=_ilu.module_from_spec(_spec); _spec.loader.exec_module(mod)
        import sys as _sys, types as _types, json as _j
        _fake=_types.ModuleType('jwt')
        def _dec(token,options=None):
            if fx.get('raises'): raise RuntimeError('x')
            return fx.get('payload')
        _fake.decode=_dec
        _saved=_sys.modules.get('jwt'); _sys.modules['jwt']=_fake
        try: return _j.dumps(mod._decode_jwt_payload_unverified('tok'),sort_keys=True)
        finally:
            if _saved is None: _sys.modules.pop('jwt',None)
            else: _sys.modules['jwt']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
