/* gate: create_pre_update_snapshots_all_profiles -> backup_gaps port. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/stat.h>
#include "watercup.h"
#include "slermes_json.h"
#include "libdb/sqlite3.h"
extern char *create_pre_update_snapshots_all_profiles(const char *invoking_home, const char *default_home, const char *profiles_root, long keep, long max_file_size);
static void mkparents(const char *path){ char buf[1400]; snprintf(buf,sizeof(buf),"%s",path); for(char *p=buf+1;*p;p++){ if(*p=='/'){ *p='\0'; mkdir(buf,0777); *p='/'; } } }
static void write_text_file(const char *path, const char *content){ mkparents(path); FILE *f=fopen(path,"wb"); if(f){ fwrite(content,1,strlen(content),f); fclose(f); } }
static void mkdb(const char *path){
 sqlite3 *db=NULL; if(sqlite3_open(path,&db)!=SQLITE_OK){ if(db) sqlite3_close(db); return; }
 sqlite3_exec(db,"CREATE TABLE sessions(id INTEGER); CREATE TABLE messages(id INTEGER); INSERT INTO sessions VALUES(1); INSERT INTO messages VALUES(1);",NULL,NULL,NULL);
 sqlite3_close(db); }
typedef struct { char **v; size_t n,cap; } slist;
static void slist_push(slist *l, const char *s){ if(l->n==l->cap){ size_t nc=l->cap?l->cap*2:16; l->v=realloc(l->v,nc*sizeof(char*)); l->cap=nc; } if(l->v) l->v[l->n++]=strdup(s); }
static int slist_cmp(const void *a,const void *b){ return strcmp(*(char*const*)a,*(char*const*)b); }
static void collect_files(const char *root, const char *rel, slist *out){
 char full[1500]; if(rel&&*rel) snprintf(full,sizeof(full),"%s/%s",root,rel); else snprintf(full,sizeof(full),"%s",root);
 DIR *d=opendir(full); if(!d) return; struct dirent *de;
 while((de=readdir(d))!=NULL){ if(strcmp(de->d_name,".")==0||strcmp(de->d_name,"..")==0) continue; char cf[1500], cr[1400]; snprintf(cf,sizeof(cf),"%s/%s",full,de->d_name); if(rel&&*rel) snprintf(cr,sizeof(cr),"%s/%s",rel,de->d_name); else snprintf(cr,sizeof(cr),"%s",de->d_name); struct stat st; if(lstat(cf,&st)!=0) continue; if(S_ISDIR(st.st_mode)) collect_files(root,cr,out); else slist_push(out,cr); }
 closedir(d); }
static int snap_count(const char *snaproot){
 DIR *d=opendir(snaproot); if(!d) return 0; int n=0; struct dirent *de;
 while((de=readdir(d))!=NULL){ if(de->d_name[0]=='.') continue; size_t l=strlen(de->d_name); if(l>=8&&strcmp(de->d_name+l-8,".partial")==0) continue; char fp[1500]; snprintf(fp,sizeof(fp),"%s/%s",snaproot,de->d_name); struct stat st; if(stat(fp,&st)==0&&S_ISDIR(st.st_mode)) n++; }
 closedir(d); return n; }
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  long keep=-1, maxfs=-1;
  json_node_t *tmp;
  tmp=fx?json_object_get(fx,"keep"):NULL; if(tmp&&tmp->type==JSON_NUMBER) keep=(long)tmp->num_val;
  tmp=fx?json_object_get(fx,"max_file_size"):NULL; if(tmp&&tmp->type==JSON_NUMBER) maxfs=(long)tmp->num_val;
  int with_olds=fx?json_get_bool(fx,"with_olds",false):0;
  char tmpl[]="wc_snapall_XXXXXX"; char *td=mkdtemp(tmpl);
  char defhome[1400], proot[1400], invok[1400];
  snprintf(defhome,sizeof(defhome),"%s/default",td?td:""); snprintf(proot,sizeof(proot),"%s/default/profiles",td?td:""); snprintf(invok,sizeof(invok),"%s/invoking",td?td:"");
  if(td){
   const char *homes2[3];
   char p[1400];
   snprintf(p,sizeof(p),"%s/config.yaml",defhome); write_text_file(p,"model: gpt-5\n");
   snprintf(p,sizeof(p),"%s/cron/jobs.json",defhome); write_text_file(p,"{\"jobs\": []}");
   snprintf(p,sizeof(p),"%s/gateway_state.json",defhome); write_text_file(p,"{}");
   snprintf(p,sizeof(p),"%s/state.db",defhome); mkparents(p); mkdb(p);
   char alice[1400], bob[1400];
   snprintf(alice,sizeof(alice),"%s/alice",proot); snprintf(bob,sizeof(bob),"%s/bob-2",proot);
   snprintf(p,sizeof(p),"%s/config.yaml",alice); write_text_file(p,"model: gpt-5\n");
   snprintf(p,sizeof(p),"%s/cron/jobs.json",alice); write_text_file(p,"{\"jobs\": [{\"id\": 1}]}");
   snprintf(p,sizeof(p),"%s/gateway_state.json",alice); write_text_file(p,"{}");
   snprintf(p,sizeof(p),"%s/state.db",alice); mkparents(p); mkdb(p);
   snprintf(p,sizeof(p),"%s/config.yaml",bob); write_text_file(p,"model: gpt-5\n");
   mkdir(invok,0777);
   if(with_olds){ char op[1400]; snprintf(op,sizeof(op),"%s/state-snapshots/20200101-000000/manifest.json",alice); write_text_file(op,"{}"); snprintf(op,sizeof(op),"%s/state-snapshots/20200102-000000/manifest.json",alice); write_text_file(op,"{}"); }
  }
  WCUP_BEGIN("create_pre_update_snapshots_all_profiles");
  char *r=td?create_pre_update_snapshots_all_profiles(invok,defhome,proot,keep,maxfs):strdup("{}");
  json_node_t *resobj=json_new_object();
  json_node_t *counts=json_new_object();
  json_node_t *snaps=json_new_object();
  json_node_t *resarr=r?json_parse(r,NULL):NULL;
  if(resarr&&resarr->type==JSON_OBJECT){
   char **keys=NULL; size_t nk=0,kcap=0;
   for(size_t ki=0;ki<resarr->c.count;ki++){ if(nk==kcap){ kcap=kcap?kcap*2:8; keys=realloc(keys,kcap*sizeof(char*)); } if(keys) keys[nk++]=resarr->c.keys[ki]; }
   if(nk>1) qsort(keys,nk,sizeof(char*),slist_cmp);
   for(size_t ki=0;ki<nk;ki++){
    const char *pname=keys[ki];
    json_node_t *sidn=json_object_get(resarr,pname);
    const char *sid=(sidn&&sidn->type==JSON_STRING)?json_string_value(sidn):"";
    char home[1400], snapdir[1500], snaproot[1400];
    if(strcmp(pname,"default")==0) snprintf(home,sizeof(home),"%s",defhome);
    else snprintf(home,sizeof(home),"%s/%s",proot,pname);
    snprintf(snaproot,sizeof(snaproot),"%s/state-snapshots",home);
    snprintf(snapdir,sizeof(snapdir),"%s/%s",snaproot,sid);
    slist files; memset(&files,0,sizeof(files)); collect_files(snapdir,"",&files);
    if(files.n>1) qsort(files.v,files.n,sizeof(char*),slist_cmp);
    json_node_t *farr=json_new_array();
    for(size_t fi=0;fi<files.n;fi++){ json_array_append(farr,json_new_string(files.v[fi])); free(files.v[fi]); }
    free(files.v);
    json_object_set(snaps,pname,farr);
    json_object_set(counts,pname,json_number_int((double)snap_count(snaproot)));
   }
   free(keys);
  }
  json_object_set(resobj,"counts",counts);
  json_object_set(resobj,"snaps",snaps);
  char *out=json_serialize(resobj); json_free(resobj); if(resarr) json_free(resarr);
  WCUP_VALSTR(out?out:"[]"); free(out); free(r);
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("create_pre_update_snapshots_all_profiles"); if (fx) json_free(fx);} return 0;}
