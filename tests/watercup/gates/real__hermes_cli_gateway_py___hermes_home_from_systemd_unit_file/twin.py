'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_hermes_home_from_systemd_unit_file'
    C_FN='cc605_home_from_unit_file_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _g=mod._hermes_home_from_systemd_unit_file.__globals__
        _saved={}
        def _patch(name,val):
            _saved[name]=_g.get(name); _g[name]=val
        _patch('get_systemd_unit_path',lambda system=False: _pl.Path('C:/home/unit.service'))
        _patch('_hermes_home_pinned_by_unit',lambda path: fx.get('home'))
        try:
            _r=mod._hermes_home_from_systemd_unit_file()
            return str(_r) if _r is not None else 'None'
        finally:
            for _n,_v in _saved.items():
                if _v is not None: _g[_n]=_v

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
