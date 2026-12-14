# build/python.mk -- one place that decides which Python the workflows use.
#
# Every Makefile target that shells out to Python goes through $(PYTHON). The resolver probes an
# override, a repo-local venv, the usual names and the Windows launcher, in that order; when none is
# found the target fails with one clear line instead of `python3: command not found` repeated per
# workflow.
#
# Override for one run:   make watercup-index PYTHON=/path/to/python
# Override for a box:     export SLERMES_PYTHON=/path/to/python

PYTHON ?= $(shell sh build/find-python.sh 2>/dev/null)

ifeq ($(strip $(PYTHON)),)
$(warning No Python 3 found. Set SLERMES_PYTHON=/path/to/python (or install python3) to run the Python-driven workflows.)
PYTHON := python3
endif

.PHONY: python-check
python-check:
	@if [ -z "$(shell sh build/find-python.sh 2>/dev/null)" ]; then \
	    echo "ERROR: no Python 3 interpreter found."; \
	    echo "       Set SLERMES_PYTHON=/path/to/python (see build/find-python.sh)."; \
	    exit 1; \
	fi
	@echo "python: $(PYTHON)"
