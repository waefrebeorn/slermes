/* gate: _safe_instance_id -> real port. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern char *agent_monitoring_gateway_health_u_safe_instance_id(const char *arg);
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ WCUP_BEGIN("_safe_instance_id");
  char *r=agent_monitoring_gateway_health_u_safe_instance_id(argv[i]); WCUP_VALSTR(r?r:"");
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_safe_instance_id"); if (r) free(r);} return 0;}
