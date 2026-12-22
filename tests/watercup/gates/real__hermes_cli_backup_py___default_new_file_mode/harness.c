/* gate: _default_new_file_mode -> default_new_file_mode */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern int default_new_file_mode(void);
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ WCUP_BEGIN("_default_new_file_mode");
  int r=default_new_file_mode(); char nb[32]; if(r>=0) snprintf(nb,sizeof(nb),"%d",r);
  WCUP_VALSTR(r>=0?nb:"null");
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_default_new_file_mode");} return 0;}
