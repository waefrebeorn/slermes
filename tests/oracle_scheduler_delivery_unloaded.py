#!/usr/bin/env python3
"""Oracle for scheduler_delivery_unloaded (cron/scheduler_delivery_unloaded.py, 7 defs).

The harness emits {"func","in","out"}; this oracle drives the LIVE, AST-extracted
Python defs with scripted recording stubs and diffs {ret, trace, state, skipped}.
NAME-ONLY trace. Fail-closed: 0 cases => 1.
Summary: 'ORACLE scheduler_delivery_unloaded: N cases, M mismatches'.
"""
import ast, copy, json, logging, os, sys, types
import __future__ as _fut

if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
if hasattr(sys.stdin, "reconfigure"):
    sys.stdin.reconfigure(encoding="utf-8", errors="replace")

_HERE = os.path.abspath(__file__)
_QUARRY = os.path.join(os.path.dirname(os.path.dirname(_HERE)), "hermes-agent")
if not os.path.isfile(os.path.join(_QUARRY, "cron", "scheduler_delivery_unloaded.py")):
    _QUARRY = os.path.join(os.path.expanduser("~"), "hermes-agent")
os.environ.setdefault("HOME", os.path.dirname(os.path.dirname(_HERE)))
os.environ.setdefault("USERPROFILE", os.path.dirname(os.path.dirname(_HERE)))
os.environ.setdefault("HERMES_HOME", os.path.join(os.path.dirname(_HERE), ".testbin", "dbg_home"))
SRC = os.path.join(_QUARRY, "cron", "scheduler_delivery_unloaded.py")

PY = {
    "_saved_home_channel": "_saved_home_channel",
    "_unloaded_home_platforms": "_unloaded_home_platforms",
    "_unloaded_home_error": "_unloaded_home_error",
    "_note_unloaded_homes": "_note_unloaded_homes",
    "moved_platform_hint": "moved_platform_hint",
    "_primary_registration": "_primary_registration",
    "_moved_platform_ref": "_moved_platform_ref",
}
ECHO = {"_note_unloaded_homes": ["skipped"]}


class AttrDict(dict):
    def __getattr__(self, k):
        if k in self:
            return self[k]
        raise AttributeError(k)
    def __setattr__(self, k, v):
        self[k] = v


def mat(v):
    if isinstance(v, dict):
        return AttrDict((k, mat(x)) for k, x in v.items())
    if isinstance(v, list):
        return [mat(x) for x in v]
    return v


def canon(v):
    if isinstance(v, BaseException):
        return {"__raise__": type(v).__name__, "message": str(v)}
    if isinstance(v, AttrDict):
        return {canon(k): canon(x) for k, x in v.items()}
    if isinstance(v, dict):
        return {canon(k): canon(x) for k, x in v.items()}
    if isinstance(v, (list, tuple, set, frozenset)):
        return [canon(x) for x in v]
    return v


class CaseCtx:
    def __init__(self, inp):
        self.inp = inp
        self.io = inp.get("io") or {}
        self.cursors = {}
        self.trace = []
        self.state = copy.deepcopy(inp.get("state") or {})

    def script_next(self, name):
        entry = self.io.get(name)
        if entry is None:
            return None
        if isinstance(entry, list):
            idx = self.cursors.get(name, 0)
            if idx >= len(entry):
                return None
            self.cursors[name] = idx + 1
            entry = entry[idx]
        return entry

    def rec(self, name):
        ctx = self
        def call(*a, **kw):
            ctx.trace.append(name)
            raw = ctx.script_next(name)
            if isinstance(raw, dict):
                eff = raw.get("state")
                if isinstance(eff, dict):
                    ctx.state.update(copy.deepcopy(eff))
                rs = raw.get("raise")
                if isinstance(rs, dict):
                    cls = {"ValueError": ValueError, "KeyError": KeyError,
                           "RuntimeError": RuntimeError}.get(rs.get("type"), Exception)
                    raise cls(rs.get("message", ""))
                return mat(raw.get("ret"))
            return mat(raw)
        return call


CURRENT = {"ctx": None}
def rec(name):
    def f(*a, **kw):
        return CURRENT["ctx"].rec(name)(*a, **kw)
    return f


# ── the module's own imports: every one is a seam ────────────────────────────
class LeftCoreSeam:
    """hermes_cli.left_core_migration.LEFT_CORE: iterating it is the seam."""

    def __iter__(self):
        v = CURRENT["ctx"].rec("LEFT_CORE")()
        return iter(v or [])


class RegistryStub:
    """gateway.platform_registry.platform_registry: get()/snapshot_registration() are seams."""

    def get(self, name):
        return mat(CURRENT["ctx"].rec("platform_registry_get")(name))

    def snapshot_registration(self, platform_key, scope=None):
        return mat(CURRENT["ctx"].rec("snapshot_registration")(platform_key, scope=scope))


class DeliveryShim:
    """cron.scheduler_delivery, reached late-bound: the three names this module reads off it."""

    _KNOWN_DELIVERY_PLATFORMS = frozenset({"webhook"})          # cron/scheduler_delivery.py:33
    _NON_PUSH_ORIGIN_PLATFORMS = frozenset({"api_server"})      # cron/scheduler_delivery.py:38

    @staticmethod
    def _iter_home_target_platforms():
        v = CURRENT["ctx"].rec("iter_home_target_platforms")()
        return v if isinstance(v, list) else []


def _pkg(name):
    m = types.ModuleType(name)
    m.__path__ = []
    return m


STUB_MODULES = {
    "hermes_cli.left_core_migration.homes": {"_merged_platform_block": "merged_platform_block"},
    "gateway.config_loader": {"platform_blocks": "platform_blocks"},
    "gateway.platform_registry": {},
    "gateway.outbound.targets": {"entry_parsed_target": "entry_parsed_target",
                                 "validated_target": "validated_target"},
    "hermes_constants": {"get_hermes_home": "get_hermes_home",
                         "get_default_hermes_root": "get_default_hermes_root",
                         "hermes_home_key": "hermes_home_key"},
    "hermes_cli.left_core_migration": {"platform_install_hint": "platform_install_hint"},
}


def install_import_stubs():
    for p in ("hermes_cli", "gateway", "gateway.outbound", "cron"):
        sys.modules.setdefault(p, _pkg(p))
    for name, attrs in STUB_MODULES.items():
        m = types.ModuleType(name)
        m.__path__ = []
        for a, sn in attrs.items():
            setattr(m, a, rec(sn))
        sys.modules[name] = m
        if "." in name:
            par, leaf = name.rsplit(".", 1)
            try:
                setattr(sys.modules[par], leaf, m)
            except Exception:
                pass
    sys.modules["hermes_cli.left_core_migration"].LEFT_CORE = LeftCoreSeam()
    sys.modules["gateway.platform_registry"].platform_registry = RegistryStub()


# ── AST extraction of the live defs ─────────────────────────────────────────
_ANN = _fut.annotations.compiler_flag


def extract():
    mod = types.ModuleType("cron.scheduler_delivery_unloaded")
    sys.modules["cron.scheduler_delivery_unloaded"] = mod
    ns = mod.__dict__
    ns.update({
        "__name__": "cron.scheduler_delivery_unloaded",
        "Optional": object,
        "logger": logging.getLogger("cron.scheduler"),
        "_delivery": DeliveryShim(),
    })
    tree = ast.parse(open(SRC, encoding="utf-8").read())
    for node in tree.body:
        if isinstance(node, (ast.Assign, ast.AnnAssign)):
            try:
                exec(compile(ast.Module(body=[node], type_ignores=[]), SRC, "exec", flags=_ANN), ns)
            except Exception:
                pass
    for node in tree.body:
        if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)) and node.name in PY:
            try:
                exec(compile(ast.Module(body=[node], type_ignores=[]), SRC, "exec", flags=_ANN), ns)
            except Exception:
                pass
    missing = [v for v in PY if not callable(ns.get(v))]
    if missing:
        print("FATAL scheduler_delivery_unloaded: extraction missing:", sorted(missing))
        sys.exit(2)
    return ns


NS = extract()
LIVE = {v: NS[v] for v in PY.values()}


def norm_ret(r):
    if isinstance(r, BaseException):
        return {"__raise__": type(r).__name__, "message": str(r)}
    if isinstance(r, tuple):
        return [canon(x) for x in r]
    return canon(r)


def run_case(func, inp):
    ctx = CaseCtx(inp)
    CURRENT["ctx"] = ctx
    install_import_stubs()
    NS["logger"] = logging.getLogger("cron.scheduler")
    NS["_delivery"] = DeliveryShim()
    out = {"ret": None, "trace": ctx.trace, "state": ctx.state}
    skipped = inp.get("skipped")
    skipped = list(skipped) if isinstance(skipped, list) else None
    try:
        if func == "_saved_home_channel":
            out["ret"] = norm_ret(LIVE[func](inp.get("platform_name") or ""))
        elif func == "_unloaded_home_platforms":
            out["ret"] = norm_ret(LIVE[func]())
        elif func == "_unloaded_home_error":
            out["ret"] = norm_ret(LIVE[func](inp.get("platform_name") or ""))
        elif func == "_note_unloaded_homes":
            LIVE[func](inp.get("names") or [], skipped)
            out["ret"] = None
            if skipped is not None:
                out["skipped"] = canon(skipped)
        elif func == "moved_platform_hint":
            out["ret"] = norm_ret(LIVE[func](inp.get("platform_name") or ""))
        elif func == "_primary_registration":
            out["ret"] = norm_ret(LIVE[func](inp.get("platform_key") or ""))
        elif func == "_moved_platform_ref":
            out["ret"] = norm_ret(LIVE[func](inp.get("platform_key") or "", inp.get("ref") or ""))
        else:
            raise KeyError(func)
    except BaseException as e:
        out["ret"] = {"__raise__": type(e).__name__, "message": str(e)}
    for k in list(out):
        if k not in ("ret", "trace", "state"):
            out[k] = canon(out[k])
    return out


def main():
    cases = mism = 0
    for line in sys.stdin:
        line = line.strip()
        if not line.startswith("{"):
            continue
        try:
            c = json.loads(line)
        except json.JSONDecodeError:
            continue
        cases += 1
        func = c.get("func", "")
        if func not in PY:
            mism += 1
            print(f"PYERR {func}: unknown func")
            continue
        try:
            want = run_case(func, c.get("in") or {})
        except Exception as e:
            mism += 1
            print(f"PYERR {func}: {type(e).__name__}: {e}")
            continue
        got = c.get("out") or {}
        ok = (got.get("trace") == want.get("trace") and got.get("ret") == want.get("ret")
              and got.get("state") == want.get("state"))
        for k in ECHO.get(func, []):
            if got.get(k) != want.get(k):
                ok = False
        if not ok:
            mism += 1
            print(f"MISMATCH {func}")
            print(f"  C  ={json.dumps(got, sort_keys=True, default=str)}")
            print(f"  PY ={json.dumps(want, sort_keys=True, default=str)}")
    print(f"ORACLE scheduler_delivery_unloaded: {cases} cases, {mism} mismatches")
    return 0 if (mism == 0 and cases > 0) else 1


if __name__ == "__main__":
    sys.exit(main())
