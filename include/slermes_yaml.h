/**
 * @defgroup slermes_yaml YAML Parser
 * @brief YAML configuration parser.
 *
 *
Thin wrapper over libyaml for reading slermes config files.
Supports key-value pairs, nested objects, arrays, and
environment variable expansion.
 *
 * @{
 */
#ifndef SLERMES_YAML_H
#define SLERMES_YAML_H

/*
 * slermes_yaml.h — Compatibility shim: redirects to libyaml.
 * The old API and new libyaml API are IDENTICAL (same function names, types).
 * This file exists only so consumers don't need to change their includes.
 */

#include "../lib/libyaml/yaml.h"

/** @} */ /* end of slermes_yaml group */
#endif /* SLERMES_YAML_H */
