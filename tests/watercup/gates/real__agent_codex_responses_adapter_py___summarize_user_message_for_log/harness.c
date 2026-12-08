/* gate: _summarize_user_message_for_log -> real port crx_summarize_user_message_for_log. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern char *crx_summarize_user_message_for_log(const char *arg);
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ WCUP_BEGIN("_summarize_user_message_for_log");
  char *r=crx_summarize_user_message_for_log(strcmp(argv[i],"NULL")==0?NULL:argv[i]); WCUP_VALSTR(r?r:"");
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_summarize_user_message_for_log"); if (r) free(r);} return 0;}
