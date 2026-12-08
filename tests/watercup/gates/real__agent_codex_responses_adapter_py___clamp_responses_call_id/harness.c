/* gate: _clamp_responses_call_id -> real port crx_clamp_responses_call_id. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern char *crx_clamp_responses_call_id(const char *arg);
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ WCUP_BEGIN("_clamp_responses_call_id");
  char *r=crx_clamp_responses_call_id(strcmp(argv[i],"NULL")==0?NULL:argv[i]); WCUP_VALSTR(r?r:"");
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_clamp_responses_call_id"); if (r) free(r);} return 0;}
