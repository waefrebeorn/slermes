'''twin for batch164:recover_rotated_compression_session.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = 'recover_rotated_compression_session'
    C_FN = 'cc164_recover_rotated_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        import json as _j
        import time as _time
        _o1 = mod._session_was_rotated_by_compression
        _o2 = mod._adopt_live_compression_child
        _o3 = mod._reopen_orphaned_parent
        mod._session_was_rotated_by_compression = lambda db, sid, store=None: bool(fx.get('rotated'))
        _seq = list(fx.get('recovered_seq') or [])
        _attempts = [0]
        def _adopt(agent, db, sid, store=None):
            _attempts[0] += 1
            _v = _seq.pop(0) if _seq else None
            return _copy.deepcopy(_v)
        mod._adopt_live_compression_child = _adopt
        _reopened = []
        mod._reopen_orphaned_parent = lambda *a: _reopened.append(a)
        import agent.agent_init_session as _ais
        _o4 = _ais.agent_interface
        _holders = list(fx.get('holders') or [])
        def _holder(sid=None, session_id=None):
            return _holders.pop(0) if _holders else None
        _store = None
        if fx.get('store_present'):
            _store = _types.SimpleNamespace(coordination=_types.SimpleNamespace(get_compression_lock_holder=lambda session_id=None: _holder(session_id=session_id)))
        _ais.agent_interface = lambda agent: _store
        _o_m = _time.sleep
        _sleeps = []
        _time.sleep = lambda s: _sleeps.append(s)
        _db = _types.SimpleNamespace(get_compression_lock_holder=lambda sid=None: _holder(sid=sid)) if fx.get('has_db') else None
        _agent = _types.SimpleNamespace(_session_db=_db, session_id='s1' if fx.get('has_session') else None)
        try:
            _r = mod.recover_rotated_compression_session(_agent)
            return f"{_j.dumps(_r, sort_keys=True)}|{_attempts[0]}|{bool(_reopened)}|{len(_sleeps)}"
        finally:
            mod._session_was_rotated_by_compression = _o1
            mod._adopt_live_compression_child = _o2
            mod._reopen_orphaned_parent = _o3
            _ais.agent_interface = _o4
            _time.sleep = _o_m

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
