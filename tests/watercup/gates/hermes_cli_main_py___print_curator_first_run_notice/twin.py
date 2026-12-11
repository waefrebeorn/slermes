'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd.py'
    PY_FN='_print_curator_first_run_notice'
    C_FN='cc486_curator_notice_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, io as _io, contextlib as _cl
        _fake=_types.ModuleType('agent.curator')
        _fake.is_enabled=lambda: bool(fx.get('enabled'))
        _fake.load_state=lambda: {'last_run_at': fx.get('last_run')}
        def _gih():
            if fx.get('hours_raises'): raise RuntimeError('x')
            return int(fx.get('hours') or 0)
        _fake.get_interval_hours=_gih
        _saved=_sys.modules.get('agent.curator'); _sys.modules['agent.curator']=_fake
        _buf=_io.StringIO()
        try:
            if fx.get('import_raises'): raise RuntimeError('imp')
            with _cl.redirect_stdout(_buf): mod._print_curator_first_run_notice()
            return _buf.getvalue()
        except Exception:
            return ''
        finally:
            if _saved is None: _sys.modules.pop('agent.curator',None)
            else: _sys.modules['agent.curator']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
