'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd.py'
    PY_FN='_validate_python_files_syntax'
    C_FN='cc460_validate_syntax_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl, tempfile as _tf, os as _os, shutil as _sh
        _root=_pl.Path(fx.get('root') or '')
        _created=False
        try:
            if fx.get('exists'):
                _root.mkdir(parents=True,exist_ok=True)
                _p=_root/(fx.get('relpath') or '')
                if not _p.exists():
                    _p.write_text(fx.get('content') or '',encoding='utf-8'); _created=True
            _r=mod._validate_python_files_syntax(str(_root),[fx.get('relpath') or ''])
            if _r[0]: return '(True, None, None)'
            return f"(False, '{_r[1]}', '{fx.get('err') or ''}')"
        finally:
            if _created:
                try: (_root/(fx.get('relpath') or '')).unlink()
                except Exception: pass

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
