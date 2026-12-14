'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/kanban_db_boards.py'
    PY_FN='create_board'
    C_FN='cc588_create_board_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, json as _json
        _gkb=mod.create_board.__globals__; _o_kb=_gkb.get('_kb')
        _gkb['_kb']=_types.SimpleNamespace(_require_slug=lambda s: s,init_db=lambda board=None: None)
        _g=mod.create_board.__globals__
        _o1=_g.get('write_board_metadata')
        if _o1 is not None: _g['write_board_metadata']=lambda slug,**kw: {'slug': slug}
        try: return _json.dumps(mod.create_board(fx.get('slug') or ''),sort_keys=True)
        finally:
            if _o_kb is not None: _gkb['_kb']=_o_kb
            if _o1 is not None: _g['write_board_metadata']=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
