'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cron/scheduler.py'
    PY_FN='_should_yield_tick_to_fresh_gateway'
    C_FN='cc1120_should_yield_tick_to_fresh_gateway_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl, warnings as _w
        _w.filterwarnings('ignore')
        try:
            _r=mod._should_yield_tick_to_fresh_gateway()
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
