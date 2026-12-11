'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cron/scheduler.py'
    PY_FN='_run_external_worker_payload'
    C_FN='cc1120_run_external_worker_payload_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl, warnings as _w
        _w.filterwarnings('ignore')
        try:
            _r=mod._run_external_worker_payload(_pl.Path('nope_p'),_pl.Path('nope_a'))
            return str(_r)
        except AttributeError:
            return 'ERROR:AttributeError'
        except KeyError:
            return 'ERROR:KeyError'
        except TypeError:
            return 'ERROR:TypeError'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
