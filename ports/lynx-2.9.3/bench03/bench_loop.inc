/* Included after native_loop.inc. Keep the 0.1 interaction tests and
 * compare I/O with fresh documents in a rotated order each round. */
typedef unsigned long BTime;
BTime benchMD;
static int br,bt,bm,bcancel,bindex,bsteps,bprofile,badSample;
static BTime bstart,bstamp,bpaint,bduration;
static char *burl;
static const char *btypes[]={"HTML","AmigaGuide","Text","Markdown","AutoDocs"};
static const char *bprofiles[]={"4K","16K","32K","ftell","local"};
static int bsizes[]={4,16,32,0,0};
static struct BSample {
 const char *name;
 int test,count,profile;
 BTime time[5],batches[5];
 struct BenchIO io[5];
 int lines[5],order[5];
} bsamples[56];
static int btotal;
static void bstatus(int done) {
 char msg[100],eta[24];
 BTime elapsed=(benchNow()-bstart)/benchHz,remain;
 int step=br*bsteps+bindex;
 strcpy(eta,"--:--");
 if(br || done) {
    remain=done?0:elapsed*(benchRuns*bsteps-step)/step;
    sprintf(eta,"%02lu:%02lu",remain/60,remain%60);
 }
 sprintf(msg,"Benchmarking %3d%% Run %d/%d Test %d/%d %s %s %02lu:%02lu ETA %s",
    done?100:step*100/(benchRuns*bsteps),br+1,benchRuns,bindex+1,bsteps,
    btypes[bt],bprofiles[bprofile],elapsed/60,elapsed%60,eta);
 mustshow=TRUE; statusline(msg); LYrefresh();
}
static int bbegin(void) {
 if((bcancel=benchPoll())!=0 || benchFailures() || badSample) return 0;
 memset(&benchIO,0,sizeof(benchIO));
 bpaint=benchBatches(); bstamp=benchNow(); return 1;
}
static void brecord(const char *name,int actions,BTime ticks,BTime batchesUsed) {
 struct BSample *s;
 int k;
 for(k=0;k<btotal;k++) {
    s=&bsamples[k];
    if(s->test==bt && s->profile==bprofile && !strcmp(s->name,name)) break;
 }
 if(k==btotal) {
    if(br || k>=56) {badSample=1;return;}
    s=&bsamples[btotal++];
    s->name=name; s->test=bt; s->count=actions; s->profile=bprofile;
 }
 if(s->order[br] || actions!=s->count) {badSample=1;return;}
 s->time[br]=ticks; s->batches[br]=batchesUsed;
 s->order[br]=bindex+1; s->io[br]=benchIO;
 s->lines[br]=HText_getNumOfLines();
 if(br && s->lines[br]!=s->lines[0]) badSample=1;
 bm++;
#ifdef VERIFY_ONLY
 printf("VERIFY %d %d %s %s %d lines %d links %d top\n",br,bt,bprofiles[bprofile],name,HText_getNumOfLines(),nlinks,HText_getTopOfScreen());
#endif
}
static void bstop(const char *name,int actions) {
 BTime ticks=benchNow()-bstamp;
 brecord(name,actions,ticks,benchBatches()-bpaint);
}
static int bopen(const char *node,int fresh) {
 int line=-1,rc;
 set_address(&newdoc,burl);
 if(node){ StrAllocCat(newdoc.address,"?node="); StrAllocCat(newdoc.address,node); }
 newdoc.line=1;newdoc.link=0;
 LYforce_no_cache=fresh; LYoverride_no_cache=FALSE;
 www_search_result=-1;
 rc=getfile(&newdoc,&line);
 LYforce_no_cache=FALSE;
 if(rc!=NORMAL || !HTMainText || !HTMainAnchor || HText_getNumOfLines()<1) return 0;
 if(bt==1 && !HTMainAnchor->guide_node_title) return 0;
 copy_address(&curdoc,&newdoc);
 curdoc.line=1; curdoc.link=0;
 return 1;
}
static void bdraw(int top,char *target) {
 int end=HText_getNumOfLines()+1-display_lines;
 if(top>end) top=end;
 if(top<0) top=0;
 curdoc.link=0;
 LYSetNewline(top+1);
 HText_pageDisplay(top+1,target);
 curdoc.line=HText_getTopOfScreen()+1;
 if(nlinks>0) LYhighlight(TRUE,0,target);
 if(NativeConsoleActive()) native_display();
 else LYrefresh();
}
static int bscroll(const char *name,int n,int delta) {
 int i;
 if(!bbegin()) return 0;
 for(i=0;i<n;i++) bdraw(HText_getTopOfScreen()+delta,"");
 bstop(name,n); return 1;
}
static int bhtml(void) {
 int i,j,last;
 static int pos[]={25,75,50,100,0};
 if(!bscroll("page_down",5,display_lines) || !bscroll("page_up",5,-display_lines)) return 0;
 if(nlinks<2 || !bbegin()) return 0;
 for(i=0;i<5;i++){
    j=(curdoc.link+1)%nlinks;
    LYhighlight(FALSE,curdoc.link,"");
    if(NativeConsoleActive()) NativeStyleLink(curdoc.link,0);
    curdoc.link=j;
    LYhighlight(TRUE,j,"");
    if(NativeConsoleActive()) NativeStyleLink(j,1);
    LYrefresh();
 }
 bstop("link_next",5);
 last=HText_getNumOfLines()+1-display_lines;
 if(!bbegin()) return 0;
 for(i=0;i<5;i++) bdraw((last*pos[i])/100,"");
 bstop("scrollbar_jump",5);
 return 1;
}
static int bnode(const char *node,int fresh) {
 char query[80];
 sprintf(query,"?node=%s",node);
 return benchHasLink(query,0,100000) && bopen(node,fresh);
}
static int bguide(void) {
 static const char *nodes[]={"WELCOME","NEEDS","INSTALL","START","SHELL"};
 static const char *refs[]={"WELCOME","START","SHELL"};
 const char *stack[3];
 int i;
 if(!bbegin()) return 0;
 for(i=0;i<5;i++) {
   if(!bnode(nodes[i],1)) return 0;
   bdraw(0,"");
 }
 bstop("next_node",5);
 if(!bopen(NULL,0)) return 0;
 bdraw(0,"");
 if(!bbegin()) return 0;
 for(i=0;i<3;i++) {
    stack[i]=i?refs[i-1]:NULL;
    if(!bnode(refs[i],0)) return 0;
    bdraw(0,"");
 }
 bstop("crossref",3);
 if(!bbegin()) return 0;
 for(i=2;i>=0;i--) {
    if(!bopen(stack[i],0)) return 0;
    bdraw(0,"");
 }
 bstop("back",3);
 return 1;
}
static int btext(void) {
 static char *keys[]={"AmigaOS","UPPER8","UPPER8"};
 int i;
 if(!bscroll("line_down",10,1) || !bscroll("line_up",10,-1)) return 0;
 if(!bbegin()) return 0;
 for(i=0;i<3;i++){
    www_search_result=-1;
    www_user_search(curdoc.line+(i==2?display_lines:0),&curdoc,keys[i],1);
    if(www_search_result<=curdoc.line+display_lines) return 0;
    bdraw(www_search_result-1,keys[i]);
 }
 bstop("search",3);
 if(!bbegin()) return 0;
 bdraw(HText_getNumOfLines(),""); bdraw(0,"");
 bstop("end_home",2);
 return 1;
}
static int bjump(const char *tag) {
 if(!HTFindPoundSelector(tag)) return 0;
 bdraw(www_search_result-1,"");
 return 1;
}
static int bmarkdown(void) {
 if(!bscroll("page_down",3,display_lines)||!bscroll("page_up",3,-display_lines)) return 0;
 if(!bbegin()||!bjump("introduction")||!bjump("links")||!bjump("process-emphasis")) return 0;
 bstop("chapter",3); return 1;
}
static int bautodoc(void) {
 static const char *index[]={"autodoc-1","autodoc-20","autodoc-51","autodoc-84","autodoc-2"};
 static const char *refs[]={"autodoc-33","autodoc-2","autodoc-76"};
 int stack[3],i,limit;
 char tag[80];
 if(!bbegin()) return 0;
 for(i=0;i<5;i++) if(!bjump(index[i])) return 0;
 bstop("entry",5);
 if(!bbegin()) return 0;
 for(i=0;i<3;i++){
   stack[i]=HText_getTopOfScreen();
   if(!HTFindPoundSelector(i==1?"autodoc-34":"autodoc-3")) return 0;
   limit=www_search_result-1;
   sprintf(tag,"#%s",refs[i]);
   if(!benchHasLink(tag,stack[i],limit) || !bjump(refs[i])) return 0;
 }
 bstop("see_also",3);
 if(!bbegin()) return 0;
 for(i=2;i>=0;i--) bdraw(stack[i],"");
 bstop("back",3);return 1;
}
static int bloadLines;
static int btest(void) {
 char path[128],resolved[512];
 int ok;
 FREE(burl);
 sprintf(path,"%s/%s",benchDir,benchFile(bt));
 if(!NativePath(path,resolved,sizeof(resolved))) return 0;
 NativeFileURL(&burl,resolved);
#ifdef VERIFY_ONLY
 printf("VERIFY URL %s\n",burl);
#endif
 benchMD=0;
 if(!bbegin()||!bopen(NULL,1)) return 0;
 bstop("load_layout",1);
 bloadLines=HText_getNumOfLines();
 if(bt==1) {
    if(!benchIO.tell || benchIO.ftell_calls!=(benchLocalPos?0:benchIO.tell)) return 0;
 } else {
    if(benchIO.bytes!=benchLength(bt) || benchIO.blocks!=(benchLength(bt)+4095)/4096) return 0;
 }
 if(bt==3) {
    memset(&benchIO,0,sizeof(benchIO));
    brecord("md4c_subset",1,benchMD,0);
 }
 /* Adjacent profiles may have identical first pages. Force the same
  * curses repaint including the clear in every first_paint. */
 clearok(stdscr,TRUE);
 if(!bbegin()) return 0;
 bdraw(0,"");
 bstop("first_paint",1);
 /* Once loaded the navigation tests no longer access the backing file. */
 if(!benchOnly && bt!=1 && bprofile!=0) return !benchFailures();
 switch(bt) {
 case 0: ok=bhtml();break;
 case 1: ok=bguide();break;
 case 2: ok=btext();break;
 case 3: ok=bmarkdown();break;
 default:ok=bautodoc();break;
 }
 return ok && !benchFailures();
}
static int bcsv(void) {
 int m,i,lo,hi;
 BTime sum;
 char buf[500];
 struct BSample *s;
 if(!benchWrite("version,target,exec,attn_flags,display,cols,rows,view_rows,clock,run,runs,test,file,bytes,crc32,lines,metric,actions,us,batches,sample,build,elapsed_us,profile,buffer_kib,guide_mode,clock_hz,overhead_ticks,ticks,order,read_calls,read_bytes,parser_blocks,tell_calls,ftell_calls,seek_calls\n"))return 0;
 for(m=0;m<btotal;m++){
   s=bsamples+m; lo=hi=0;sum=0;
   for(i=1;i<benchRuns;i++){
      if(s->time[i]<s->time[lo]) lo=i;
      if(s->time[i]>=s->time[hi]) hi=i;
   }
   for(i=0;i<benchRuns+(benchRuns==5);i++){
      int t=s->test,q=s->profile,mean=i==5;
      int run=mean?0:i+1,lines=s->lines[mean?0:i];
      BTime us;
      const char *kind=i==5?"trimmed_mean":benchRuns==1?"quick":i==lo?"best":i==hi?"worst":"keep";
      /* With an in-argument conditional call, vbcc PPC can branch past
       * the preceding sprintf argument stores on the trimmed-mean row. */
      if(mean) us=(sum+1)/3;
      else {
         us=benchUs(s->time[i]);
         if(i!=lo && i!=hi) sum+=us;
      }
      sprintf(buf,"0.3,%s,%lu,%04lx," BENCH_SCREEN ",%d,%d,%d," BENCH_CLOCK ",%d,%d,%s,%s,%lu,%08lx,%d,%s,%d,%lu,",
       BENCH_TARGET,benchOS(),benchCpu(),LYcols,LYlines,display_lines,run,benchRuns,
       btypes[t],benchFile(t),benchLength(t),benchCrc(t),lines,s->name,s->count,us);
      if(i<5) sprintf(buf+strlen(buf),"%lu",s->batches[i]);
      sprintf(buf+strlen(buf),",%s," BENCH_ENGINE ",%lu,%s,",kind,bduration,bprofiles[q]);
      if(t==1) sprintf(buf+strlen(buf),",%s,",bprofiles[q]);
      else sprintf(buf+strlen(buf),"%d,,",bsizes[q]);
      sprintf(buf+strlen(buf),"%lu,%lu,",benchHz,benchCost);
      if(i==5) strcat(buf,",,,,,,,\n");
      else {
         struct BenchIO *io=&s->io[i];
         sprintf(buf+strlen(buf),"%lu,%d,",s->time[i],s->order[i]);
         if(t==1) sprintf(buf+strlen(buf),",,,%lu,%lu,%lu\n",io->tell,io->ftell_calls,io->seeks);
         else sprintf(buf+strlen(buf),"%lu,%lu,%lu,,,\n",io->reads,io->bytes,io->blocks);
      }
      if(!benchWrite(buf)) return 0;
   }
 }
 return 1;
}
static int runBench(void) {
 int ok=0,q,n,refLines;
 LYSetWarningDelay("0");
#ifdef DISP_PARTIAL
 display_partial_flag=FALSE;
#endif
 enable_scrollback=FALSE;
 no_title=TRUE;
 user_mode=ADVANCED_MODE;
 LYSetDisplayLines();
 mustshow=TRUE; statusline("Benchmarking   0% Preparing local documents in RAM..."); LYrefresh();
 if(!benchSetup()) {
    printf("Benchmark setup failed. Check PAL screen, timer, RAM, Docs and output name: %s\n",benchOut);
    goto end;
 }
 bsteps=benchOnly?6:14;
 bstart=benchNow();
 for(br=0;br<benchRuns;br++){
    bm=bindex=0;
    for(bt=0;bt<5;bt++){
       n=bt==1?2:benchOnly?1:3;
       refLines=0;
       for(q=0;q<n;q++){
          if(bt==1) bprofile=3+(q+br)%2;
          else if(benchOnly) bprofile=benchOnly==4?0:benchOnly==16?1:2;
          else bprofile=(q+br+bt)%3;
          benchBufferKiB=bsizes[bprofile];
          benchLocalPos=bprofile==4;
          benchDropCache();
          bstatus(0);
          if(!btest() || badSample) {
             printf("Benchmark %s: run %d, %s %s, metric %d\n",bcancel?"cancelled":"failed",br+1,btypes[bt],bprofiles[bprofile],bm+1);
             goto end;
          }
          if(refLines && bloadLines!=refLines) {
             printf("Line count mismatch in %s\n",btypes[bt]);
             goto end;
          }
          refLines=bloadLines;
          bindex++;
       }
    }
    if(bm!=btotal || bindex!=bsteps || bm!=(benchOnly?33:51)) goto end;
 }
 bduration=benchUs(benchNow()-bstart);
 br--;bt--;bindex--;
 ok=bcsv();
 if(ok) {benchComplete=1;bstatus(1);napms(500);}
end:
 FREE(burl);
 if(!benchEnd()) ok=0;
 if(ok) printf("ALynx 0.3 %s  %d run(s) in %lu s. CSV: %s\n",BENCH_TARGET,benchRuns,bduration/1000000UL,benchOut);
 else printf("Benchmark incomplete. Discard partial results.\n");
 return ok?0:20;
}
