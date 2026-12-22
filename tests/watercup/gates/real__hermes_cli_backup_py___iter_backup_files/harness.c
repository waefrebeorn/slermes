/* gate: _iter_backup_files -> backup_gaps port. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include "watercup.h"
#include "slermes_json.h"
extern char *iter_backup_files(const char *root, const char *out_path);
static void mkparents(const char *path){ char buf[1400]; snprintf(buf,sizeof(buf),"%s",path); for(char *p=buf+1;*p;p++){ if(*p=='/'){ *p='\0'; mkdir(buf,0777); *p='/'; } } }
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  char tmpl[]="wc_iter_XXXXXX"; char *td=mkdtemp(tmpl);
  json_node_t *tree=fx?json_object_get(fx,"tree"):NULL;
  json_node_t *outn=fx?json_object_get(fx,"out_rel"):NULL;
  const char *out_rel=(outn&&outn->type==JSON_STRING)?json_string_value(outn):"out.zip";
  if(td && tree && tree->type==JSON_ARRAY){
   size_t tn=json_len(tree);
   for(size_t ti=0;ti<tn;ti++){ json_node_t *e=json_get(tree,ti); if(!e||e->type!=JSON_ARRAY||json_len(e)<2) continue;
    json_node_t *rp=json_get(e,0), *kd=json_get(e,1);
    if(!rp||rp->type!=JSON_STRING||!kd||kd->type!=JSON_STRING) continue;
    char full[1400]; snprintf(full,sizeof(full),"%s/%s",td,rp->str_val);
    if(strcmp(kd->str_val,"dir")==0){ mkparents(full); mkdir(full,0777); }
    else { mkparents(full); FILE *f=fopen(full,"wb"); if(f){ json_node_t *ct=json_len(e)>2?json_get(e,2):NULL; if(ct&&ct->type==JSON_STRING) fwrite(ct->str_val,1,strlen(ct->str_val),f); fclose(f); } }
   }
  }
  char outp[1400]; snprintf(outp,sizeof(outp),"%s/%s",td?td:"",out_rel);
  WCUP_BEGIN("_iter_backup_files");
  char *r=td?iter_backup_files(td,outp):strdup("[]"); WCUP_VALSTR(r?r:"[]"); free(r);
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_iter_backup_files"); if (fx) json_free(fx);} return 0;}
