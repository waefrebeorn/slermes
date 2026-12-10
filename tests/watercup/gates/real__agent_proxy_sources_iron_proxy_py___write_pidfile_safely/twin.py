'''twin for batch195:_write_pidfile_safely.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/proxy_sources/iron_proxy.py'
    PY_FN = '_write_pidfile_safely'
    C_FN = 'cc195_write_pidfile_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl, tempfile, copy as _copy
        _root = _pl.Path(tempfile.mkdtemp())
        _pidfile = _root / 'iron-proxy.pid'
        _o1 = mod._read_pid
        _o2 = mod._pid_alive
        _o3 = mod._fd_owned_by_us
        _o4 = mod._write_private_file
        _o5 = mod._proxy_nonce
        mod._read_pid = lambda: _copy.deepcopy(fx.get('existing_pid'))
        mod._pid_alive = lambda pid: bool(fx.get('existing_alive'))
        mod._fd_owned_by_us = lambda fd: bool(fx.get('owned')) if fx.get('owned_set') else True
        _nonce_writes = []
        mod._write_private_file = lambda path, data: _nonce_writes.append(str(path))
        mod._proxy_nonce = _copy.deepcopy(fx.get('nonce'))
        if fx.get('exists_first'):
            _pidfile.write_text('999', encoding='utf-8')
        try:
            mod._write_pidfile_safely(_pidfile, int(fx.get('pid') or 0))
            _written = _pidfile.read_text(encoding='utf-8') if _pidfile.exists() else ''
            return f"written:{_written}|nonce:{1 if _nonce_writes else 0}"
        except RuntimeError as _e:
            _m = str(_e)
            _kind = 'in-progress' if 'in progress' in _m else ('refusing' if 'Refusing' in _m else 'owner')
            return f"ERROR:RuntimeError:{_kind}"
        except OSError:
            return 'ERROR:OSError'
        finally:
            mod._read_pid = _o1
            mod._pid_alive = _o2
            mod._fd_owned_by_us = _o3
            mod._write_private_file = _o4
            mod._proxy_nonce = _o5

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
