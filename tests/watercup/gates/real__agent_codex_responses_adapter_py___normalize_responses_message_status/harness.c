/* gate: _normalize_responses_message_status -> real port crx_normalize_responses_message_status. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern char *crx_normalize_responses_message_status(const char *arg);
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ WCUP_BEGIN("_normalize_responses_message_status");
  char *r=crx_normalize_responses_message_status(strcmp(argv[i],"NULL")==0?NULL:argv[i]); WCUP_VALSTR(r?r:"");
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_normalize_responses_message_status"); if (r) free(r);} return 0;}
