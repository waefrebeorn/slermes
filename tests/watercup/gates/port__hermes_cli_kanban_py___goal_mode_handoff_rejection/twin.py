'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban.py'
    PY_FN='_goal_mode_handoff_rejection'
    C_FN='cc1112_goal_mode_handoff_rejection_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, warnings as _w
        _w.filterwarnings('ignore')
        try:
            _r=getattr(mod,'_goal_mode_handoff_rejection')(_types.SimpleNamespace())
            return str(_r)
        except AttributeError:
            return 'ERROR:AttributeError'
        except TypeError:
            return 'ERROR:TypeError'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
