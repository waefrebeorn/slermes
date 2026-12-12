'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/config.py'
    PY_FN='_secure_file'
    C_FN='cc1129_secure_file_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl, warnings as _w
        _w.filterwarnings('ignore')
        try:
            _pl.Path('C:/Users/eman5/AppData/Local/hermes/cache/scratch/secure_probe.txt').write_text('x')
            _r=mod._secure_file(_pl.Path('C:/Users/eman5/AppData/Local/hermes/cache/scratch/secure_probe.txt'))
            return str(_r)
        except Exception as _e:
            return 'ERROR:'+type(_e).__name__

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
