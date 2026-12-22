/* tips.h — C11 port of slermes_cli/tips.py API surface. */

#ifndef SLERMES_CLI_TIPS_H
#define SLERMES_CLI_TIPS_H

/**
 * PoP: hcli_get_random_tip @ slermes_cli/tips.py:get_random_tip
 * Return a random tip string (mirrors Python random.choice(TIPS)).
 */
const char *hcli_get_random_tip(void);

#endif /* SLERMES_CLI_TIPS_H */
