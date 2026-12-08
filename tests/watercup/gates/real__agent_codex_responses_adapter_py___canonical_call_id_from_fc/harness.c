/* gate: _canonical_call_id_from_fc -> real port canonical_call_id_from_fc. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern char *canonical_call_id_from_fc(const char *arg);
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ WCUP_BEGIN("_canonical_call_id_from_fc");
  char *r=canonical_call_id_from_fc(strcmp(argv[i],"NULL")==0?NULL:argv[i]); WCUP_VALSTR(r?r:"");
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_canonical_call_id_from_fc"); if (r) free(r);} return 0;}
