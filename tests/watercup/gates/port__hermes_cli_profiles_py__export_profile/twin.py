'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/profiles.py'
    PY_FN='export_profile'
    C_FN='cc976_export_profile_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _old=mod._existing_profile_dir
        def _raise(n):
            raise ValueError('nope')
        mod._existing_profile_dir=_raise
        try:
            _r=mod.export_profile('nope1','out.tar.gz')
            return str(_r)
        except ValueError as e:
            return 'raised:ValueError:'+str(e)
        finally:
            mod._existing_profile_dir=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
