'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='main'
    C_FN='cc993_main_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _old=mod._guard_corrupt_user_config
        def _raise():
            raise SystemExit(3)
        mod._guard_corrupt_user_config=_raise
        try:
            _r=mod.main()
            return str(_r)
        except SystemExit as e:
            return 'raised:SystemExit:'+str(e.code)
        finally:
            mod._guard_corrupt_user_config=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
