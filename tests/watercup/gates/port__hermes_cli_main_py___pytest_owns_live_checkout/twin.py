'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='_pytest_owns_live_checkout'
    C_FN='cc565_pytest_owns_checkout_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl, os as _os
        _g=mod._pytest_owns_live_checkout.__globals__; _o1=_g.get('project_root_str')
        _env=dict(_os.environ)
        if fx.get('in_env'): _os.environ['PYTEST_CURRENT_TEST']='x'
        else: _os.environ.pop('PYTEST_CURRENT_TEST',None)
        if _o1 is not None: _g['project_root_str']=lambda: 'C:/root' if fx.get('is_root') else 'C:/other'
        try: return str(mod._pytest_owns_live_checkout(_pl.Path('C:/root')))
        finally:
            _os.environ.clear(); _os.environ.update(_env)
            if _o1 is not None: _g['project_root_str']=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
