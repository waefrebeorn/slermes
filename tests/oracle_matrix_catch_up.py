#!/usr/bin/env python3
"""Oracle for the Matrix catch-up port
(src/plugins/platforms/matrix/adapter_catch_up.c).

Loads the LIVE plugins/platforms/matrix/adapter_catch_up.py HERMETICALLY: the
module body only imports stdlib (json/logging/time/asyncio.sleep/os.replace), and
`from mautrix.client.state_store import MemorySyncStore` lives INSIDE
persistent_sync_store, so it is never executed. A fake mautrix package tree is
registered in sys.modules anyway, plus a meta_path guard that refuses any import
of it, so a future stray import cannot reach the network or the real adapter.

Driven through seams, not re-implemented:
  - logger.info/warning/error are replaced by a recorder that renders
    "<fmt> % <args>" and records it (the _log_skips TEXT is part of the
    contract, unlike the flow7 port which only compares call order/name);
  - store_dir is a pathlib double whose read_text()/exists()/unlink() record
    and return the SAME scripted results the C harness feeds its universal seam;
  - persistent_sync_store (mautrix) is seamed.

Compares {"ret","trace","state"} per case. Fail-closed: a missing live def or 0
cases => exit 2. Per-case wrapper catches BaseException. Scripted raises
round-trip their spec verbatim; unscripted live raises project
{__raise__, message}.

Summary: 'ORACLE matrix_catch_up: N cases, M mismatches', exit 1 when M>0.
"""
import builtins
import json
import os
import re
import sys
import types
from pathlib import Path

sys.stdout.reconfigure(encoding="utf-8", errors="replace")
sys.stdin.reconfigure(encoding="utf-8", errors="replace")

_REPO = Path(__file__).resolve().parent.parent
Q = os.path.expanduser("~/hermes-agent")
A_SRC = os.path.join(Q, "plugins", "platforms", "matrix", "adapter_catch_up.py")

# EXACTLY the C hmcu_call / hmcu_log seam names (set-equality enforced below).
SEAM_NAMES = [
    "logger.info", "logger.warning", "path.read_text",
    "store.exists", "store.unlink", "persistent_sync_store",
]

OPS = [
    "resolve_catch_up_window", "load_since", "_joined_since_checkpoint",
    "select_catch_up_ids", "_rate_limited", "_cursor_rejected", "constants",
    "init", "start_connect", "take_exemption", "count_skip",
    "report_initial_sync", "flush_backlog", "_log_skips", "prepare_store",
]

REQUIRED = [
    "resolve_catch_up_window", "load_since", "_joined_since_checkpoint",
    "select_catch_up_ids", "_rate_limited", "_cursor_rejected",
    "_NO_GRACE_SKIPS", "_RETRY_DELAYS", "MatrixCatchUp",
]


# ── hermetic load ─────────────────────────────────────────────────────────
def _hermetic_mautrix():
    for name in ("mautrix", "mautrix.client", "mautrix.client.state_store"):
        if name in sys.modules:
            continue
        m = types.ModuleType(name)
        m.__path__ = []
        sys.modules[name] = m
    sys.modules["mautrix.client.state_store"].MemorySyncStore = type(
        "MemorySyncStore", (), {})

    class _Guard:
        def find_spec(self, fullname, path=None, target=None):
            if fullname.split(".")[0] == "mautrix":
                raise ImportError(
                    f"oracle: refusing to import {fullname} "
                    "(persistent_sync_store is seamed, not executed)")
            return None

    sys.meta_path.insert(0, _Guard())


def load_reference():
    src = open(A_SRC, encoding="utf-8").read()
    mod = types.ModuleType("hmcu_live_reference")
    mod.__file__ = A_SRC
    sys.modules[mod.__name__] = mod
    exec(compile(src, A_SRC, "exec"), mod.__dict__)
    missing = [n for n in REQUIRED if not hasattr(mod, n)]
    if missing:
        print(f"FATAL oracle_matrix_catch_up: live module lost names: {missing}")
        sys.exit(2)
    return mod


_hermetic_mautrix()
LIVE = load_reference()


# ── representation helpers (shared with the C port) ───────────────────────
def canon(v):
    def conv(x):
        if isinstance(x, types.SimpleNamespace):
            return {k: conv(val) for k, val in vars(x).items()}
        if isinstance(x, (set, frozenset)):
            return sorted(conv(i) for i in x)
        if isinstance(x, dict):
            return {k: conv(val) for k, val in x.items()}
        if isinstance(x, (list, tuple)):
            return [conv(i) for i in x]
        if isinstance(x, (bytes, bytearray)):
            return list(x)
        if isinstance(x, float) and x.is_integer():
            return int(x)
        if isinstance(x, BaseException):
            return {"__raise__": type(x).__name__, "message": str(x)}
        return x
    return json.loads(json.dumps(conv(v), ensure_ascii=False, default=str))


def make_exc(spec):
    spec = spec or {}
    kind = spec.get("type", "RuntimeError")
    cls = getattr(builtins, kind, None)
    if not (isinstance(cls, type) and issubclass(cls, BaseException)):
        cls = type(kind, (Exception,), {})
    exc = cls(spec.get("message", ""))
    for k, v in (spec.get("attrs") or {}).items():
        setattr(exc, k, v)
    return exc


# ── scripted seams ────────────────────────────────────────────────────────
_MISSING = object()
_CUR = None


class Ctx:
    def __init__(self, io):
        self.io = io or {}
        self.cursors = {}
        self.trace = []
        self.scripted = []

    def _record_raise(self, name, args, exc, spec=None):
        if spec is None:
            spec = {"__raise__": type(exc).__name__, "message": str(exc)}
        self.scripted.append((exc, spec))
        self.trace.append({"name": name, "args": args, "ret": spec})
        raise exc

    def call(self, name, args):
        entry = self.io.get(name, _MISSING)
        used = entry
        if entry is _MISSING:
            self._record_raise(name, args, RuntimeError(f"no script for {name}"))
        if isinstance(entry, list):
            idx = self.cursors.get(name, 0)
            if idx >= len(entry):
                self._record_raise(name, args, RuntimeError(f"script exhausted for {name}"))
            self.cursors[name] = idx + 1
            used = entry[idx]
        if isinstance(used, dict) and used.get("__script__"):
            if isinstance(used.get("raise"), dict):
                sp = used["raise"]
                spec = {"__raise__": sp.get("type", "RuntimeError"),
                        "message": sp.get("message", "")}
                self._record_raise(name, args, make_exc(sp), spec)
            ret = used.get("ret")
        else:
            ret = used
        self.trace.append({"name": name, "args": canon(args), "ret": canon(ret)})
        return ret

    def spec_for(self, exc):
        for e, spec in self.scripted:
            if e is exc:
                return spec
        return None


def _render(fmt, args):
    if not args:
        return fmt
    try:
        return fmt % args
    except Exception:
        return fmt


class Logger:
    """logger.<level>(fmt, *args) -> a RECORDED seam carrying the rendered text.

    Python logging never fails and always returns None, so a log record is
    recorded unconditionally (it is an observable decision, not an injected
    dependency that needs a fixture script).
    """

    def _emit(self, level, fmt, args):
        _CUR.trace.append({"name": f"logger.{level}",
                           "args": {"message": _render(fmt, args)},
                           "ret": None})
        return None

    def info(self, fmt, *a, **k):
        return self._emit("info", fmt, a)

    def warning(self, fmt, *a, **k):
        return self._emit("warning", fmt, a)

    def __getattr__(self, name):
        raise RuntimeError(
            f"oracle: live code logged at level {name!r}, which this port does not seam")


class FileDouble(str):
    """pathlib.Path double: the file's CONTENT is the script."""

    def read_text(self, encoding=None, errors=None):
        raw = _CUR.call("path.read_text",
                        {"path": str(self), "encoding": encoding})
        # The seam hands back the file's TEXT-AS-BYTES; decode utf-8-sig here so
        # the live json.loads sees what the real decoder would produce.
        if encoding == "utf-8-sig" and isinstance(raw, str) and raw.startswith("\ufeff"):
            raw = raw[1:]
        return raw

    def exists(self):
        return _CUR.call("store.exists", {"path": str(self)})

    def unlink(self, missing_ok=False):
        return _CUR.call("store.unlink", {"path": str(self)})


class PathDouble(str):
    def __truediv__(self, name):
        base = str(self)
        if not base:
            return FileDouble(str(name))
        if base.endswith("/"):
            return FileDouble(base + str(name))
        return FileDouble(base + "/" + str(name))


def seam_persistent_sync_store(store_dir, user_id):
    return _CUR.call("persistent_sync_store",
                     {"store_dir": str(store_dir), "user_id": user_id})


LIVE.logger = Logger()
LIVE.persistent_sync_store = seam_persistent_sync_store


# ── drives ────────────────────────────────────────────────────────────────
def _state_in(state, args):
    st = state or {}
    window = st.get("window", args.get("window", 0))
    obj = LIVE.MatrixCatchUp(window)
    obj._exempt = set(st.get("exempt") or [])
    sk = st.get("skips")
    obj._skips = tuple(sk) if sk else LIVE._NO_GRACE_SKIPS
    obj._backlog_open = bool(st.get("backlog_open", False))
    obj.active = bool(st.get("active", False))
    return obj


def proj_state(obj):
    skipped, oldest, newest = obj._skips
    return {
        "window": obj.window,
        "exempt": sorted(obj._exempt),
        "skips": [skipped, oldest, newest],
        "backlog_open": bool(obj._backlog_open),
        "active": bool(obj.active),
    }


def drive_state(op, args, state):
    """Return (ret, projected_state, exc). exc is re-raised by drive() so the
    scripted spec still round-trips, but the MUTATED state is what gets echoed
    (prepare_store arms self.active before it can fail)."""
    if op == "init":
        return None, proj_state(LIVE.MatrixCatchUp(args.get("window", 0))), None
    obj = _state_in(state, args)
    exc = None
    ret = None
    try:
        if op == "start_connect":
            obj.start_connect()
        elif op == "take_exemption":
            ret = obj.take_exemption(args.get("event_id"))
        elif op == "count_skip":
            obj.count_skip(args.get("age"))
        elif op == "report_initial_sync":
            obj.report_initial_sync(args.get("encrypted"))
        elif op == "flush_backlog":
            obj.flush_backlog()
        elif op == "_log_skips":
            obj._log_skips(args.get("phase"))
        elif op == "prepare_store":
            obj.prepare_store(types.SimpleNamespace(), PathDouble(args.get("store_dir") or ""),
                              args.get("user_id"), inbound=bool(args.get("inbound")))
        else:
            raise RuntimeError(f"unknown op {op}")
    except BaseException as e:   # noqa: BLE001 -- the case contract wants it
        exc = e
        ret = None
    return ret, proj_state(obj), exc


def drive(op, inp):
    global _CUR
    inp = inp or {}
    args = inp.get("args") or {}
    state = inp.get("state") or {}
    ctx = Ctx(inp.get("io"))
    _CUR = ctx
    st_out = state
    try:
        if op == "resolve_catch_up_window":
            ret = LIVE.resolve_catch_up_window(args.get("extra"))
        elif op == "load_since":
            ret = LIVE.load_since(PathDouble(args.get("store_dir") or ""),
                                  args.get("user_id"))
        elif op == "_joined_since_checkpoint":
            ret = LIVE._joined_since_checkpoint(args.get("event"), args.get("user_id"),
                                                args.get("saved_at"))
        elif op == "select_catch_up_ids":
            kw = {"saved_at": args.get("saved_at"), "user_id": args.get("user_id")}
            if "cap" in args:
                ret = LIVE.select_catch_up_ids(args.get("sync_data"), args.get("startup_ts"),
                                               args.get("window"), args["cap"], **kw)
            else:
                ret = LIVE.select_catch_up_ids(args.get("sync_data"), args.get("startup_ts"),
                                               args.get("window"), **kw)
        elif op == "_rate_limited":
            ret = LIVE._rate_limited(make_exc(args.get("exc")))
        elif op == "_cursor_rejected":
            ret = LIVE._cursor_rejected(make_exc(args.get("exc")))
        elif op == "constants":
            ret = {"no_grace_skips": list(LIVE._NO_GRACE_SKIPS),
                   "retry_delays": list(LIVE._RETRY_DELAYS)}
        else:
            ret, st_out, state_exc = drive_state(op, args, state)
            if state_exc is not None:
                raise state_exc
    except BaseException as exc:
        spec = ctx.spec_for(exc)
        ret = spec if spec is not None else {"__raise__": type(exc).__name__,
                                             "message": str(exc)}
    return {"ret": canon(ret), "trace": canon(ctx.trace), "state": canon(st_out)}


# ── seam-name cross-check (C / oracle / fixtures) ─────────────────────────
def _c_src():
    return (_REPO / "src" / "plugins" / "platforms" / "matrix" / "adapter_catch_up.c").read_text(
        encoding="utf-8")


def cross_check():
    registry = set(SEAM_NAMES)
    csrc = _c_src()
    cseams = set(re.findall(r'hmcu_call\s*\(\s*ctx\s*,\s*"([^"]+)"', csrc))
    cseams |= {"logger." + lv for lv in re.findall(r'hmcu_log\s*\(\s*ctx\s*,\s*"(\w+)"', csrc)}
    if cseams != registry:
        print(f"FATAL oracle_matrix_catch_up: seam set drift C vs registry: "
              f"extra={sorted(cseams - registry)} missing={sorted(registry - cseams)}")
        sys.exit(2)
    osrc = Path(__file__).read_text(encoding="utf-8")
    used = set(re.findall(r'_CUR\.call\(\s*"([^"]+)"', osrc))
    used |= {"logger." + lv for lv in re.findall(r'def (info|warning)\(self', osrc)}
    if used != registry:
        print(f"FATAL oracle_matrix_catch_up: seam set drift oracle vs registry: "
              f"extra={sorted(used - registry)} missing={sorted(registry - used)}")
        sys.exit(2)
    fix = _REPO / "tests" / "fixtures" / "matrix_catch_up.jsonl"
    if fix.exists():
        fix_keys, fix_ops = set(), set()
        for line in fix.open(encoding="utf-8"):
            line = line.strip()
            if not line:
                continue
            case = json.loads(line)
            fix_keys |= set((case.get("in") or {}).get("io") or {})
            fix_ops.add(case.get("op", ""))
        if not fix_keys <= registry:
            print(f"FATAL oracle_matrix_catch_up: fixture io keys outside the registry: "
                  f"{sorted(fix_keys - registry)}")
            sys.exit(2)
        if not fix_ops <= set(OPS):
            print(f"FATAL oracle_matrix_catch_up: fixture ops outside the table: "
                  f"{sorted(fix_ops - set(OPS))}")
            sys.exit(2)
        if set(OPS) - fix_ops:
            print(f"FATAL oracle_matrix_catch_up: ops with no fixture case: "
                  f"{sorted(set(OPS) - fix_ops)}")
            sys.exit(2)


def first_trace_diff(want, got):
    wt, gt = want.get("trace") or [], got.get("trace") or []
    for i in range(max(len(wt), len(gt))):
        w = wt[i] if i < len(wt) else None
        g = gt[i] if i < len(gt) else None
        if w != g:
            return i, w, g
    return None, None, None


def report_mismatch(op, want, got, shown):
    if shown >= 40:
        return
    print(f"MISMATCH {op}:")
    if want.get("ret") != got.get("ret"):
        print(f"  ret want={json.dumps(want.get('ret'), ensure_ascii=False)[:400]}")
        print(f"  ret got ={json.dumps(got.get('ret'), ensure_ascii=False)[:400]}")
    i, w, g = first_trace_diff(want, got)
    if i is not None:
        print(f"  trace[{i}] want={json.dumps(w, ensure_ascii=False)[:400]}")
        print(f"  trace[{i}] got ={json.dumps(g, ensure_ascii=False)[:400]}")
    ws, gs = want.get("state") or {}, got.get("state") or {}
    if ws != gs:
        keys = [k for k in set(ws) | set(gs) if ws.get(k) != gs.get(k)]
        print(f"  state diff keys: {sorted(keys)[:10]}")
        for k in sorted(keys)[:4]:
            print(f"    {k}: want={json.dumps(ws.get(k), ensure_ascii=False)[:200]} "
                  f"got={json.dumps(gs.get(k), ensure_ascii=False)[:200]}")


def main():
    cross_check()
    n = m = shown = 0
    for line in sys.stdin:
        line = line.strip()
        if not line:
            continue
        try:
            rec_in = json.loads(line)
        except Exception as exc:
            m += 1
            print(f"MISMATCH <unparsable harness line>: {exc}")
            continue
        n += 1
        op = rec_in.get("op", "")
        inp = rec_in.get("in") or {}
        got = rec_in.get("out")
        if not isinstance(got, dict) or "error" in got:
            m += 1
            print(f"MISMATCH {op}: harness emitted no result: {got}")
            continue
        try:
            want = drive(op, inp)
        except BaseException as exc:
            m += 1
            print(f"MISMATCH {op}: oracle drive raised {type(exc).__name__}: {exc}")
            continue
        g = canon(got)
        if g != want:
            m += 1
            report_mismatch(op, want, g, shown)
            shown += 1
    print(f"ORACLE matrix_catch_up: {n} cases, {m} mismatches")
    if n == 0:
        sys.exit(2)
    sys.exit(1 if m else 0)


if __name__ == "__main__":
    main()
