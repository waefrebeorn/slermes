/* gate: _split_responses_tool_id -> real port crx_split_responses_tool_id. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern char *crx_split_responses_tool_id(const char *arg);
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ WCUP_BEGIN("_split_responses_tool_id");
  char *r=crx_split_responses_tool_id(strcmp(argv[i],"NULL")==0?NULL:argv[i]); WCUP_VALSTR(r?r:"");
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_split_responses_tool_id"); if (r) free(r);} return 0;}
