# build/guard.mk -- preflight checks for targets whose tool may simply not be installed.
#
# Without these a missing tool surfaces as `make: cppcheck: No such file or directory` (or, worse, a
# recipe that half-runs). The message says which target needs what and that nothing was produced, so
# a missing optional tool is never mistaken for a broken build.
#
# Usage:   @$(call require_tool,cppcheck,static-analysis)

define require_tool
	@command -v $(1) >/dev/null 2>&1 || { \
	    echo "ERROR: '$(1)' is not installed -- 'make $(2)' cannot run."; \
	    echo "       Nothing was produced. Install $(1) or use a target that does not need it."; \
	    exit 1; }
endef
