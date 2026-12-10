'''twin for batch365:_read_systemd_user_from_unit.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway.py'
    PY_FN = '_read_systemd_user_from_unit'
    C_FN = 'cc365_read_unit_user_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from pathlib import Path as _Path
        import tempfile as _tf, os as _os
        if fx.get('exists'):
            _fd, _name = _tf.mkstemp(suffix='.service')
            with _os.fdopen(_fd, 'w', encoding='utf-8') as _fh:
                _fh.write(fx.get('text') or '')
            _target = _Path(_name)
        else:
            _target = _Path('definitely_missing_unit_365.service')
        try:
            _r = mod._read_systemd_user_from_unit(_target)
            return _r if _r is not None else 'None'
        finally:
            if fx.get('exists'):
                try:
                    _target.unlink()
                except Exception:
                    pass

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
