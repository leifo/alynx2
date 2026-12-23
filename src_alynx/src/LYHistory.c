#include "HTUtils.h"
#include "tcp.h"
#include "LYUtils.h"
#include "LYHistory.h"
#include "LYPrint.h"
#include "LYDownload.h"
#include "LYGlobalDefs.h"
#include "LYShowInfo.h"

#ifdef DIRED_SUPPORT
#include "LYUpload.h"
#include "LYLocal.h"
#endif

#include "LYexit.h"
#include "LYLeaks.h"

static document forward_history[MAXHIST];
static int nforward;

int LYHistoryPage(const char *title)
{
    if (!title)
        return TRUE;
    return strcmp(title, HISTORY_PAGE_TITLE) &&
           strcmp(title, PRINT_OPTIONS_TITLE) &&
           strcmp(title, DOWNLOAD_OPTIONS_TITLE) &&
           strcmp(title, SHOWINFO_TITLE)
#ifdef DIRED_SUPPORT
           && strcmp(title, DIRED_MENU_TITLE)
           && strcmp(title, UPLOAD_OPTIONS_TITLE)
           && strcmp(title, PERMIT_OPTIONS_TITLE)
#endif
           ;
}

void LYCopyDocument(document *target, const document *source)
{
    StrAllocCopy(target->title, source->title);
    StrAllocCopy(target->address, source->address);
    StrAllocCopy(target->post_data, source->post_data);
    StrAllocCopy(target->post_content_type, source->post_content_type);
    target->link = source->link;
    target->line = source->line;
    target->isHEAD = source->isHEAD;
}

static void discard_forward_entry(void)
{
    document *entry = &forward_history[--nforward];

    free_and_clear(&entry->title);
    free_and_clear(&entry->address);
    free_and_clear(&entry->post_data);
    free_and_clear(&entry->post_content_type);
}

int LYCanGoForward(void)
{
    return nforward > 0;
}

int LYPeekForward(document *doc)
{
    if (!nforward)
        return FALSE;
    LYCopyDocument(doc, &forward_history[nforward - 1]);
    return TRUE;
}

void LYRememberForward(const document *doc)
{
    if (nforward < MAXHIST && doc->address && *doc->address && LYHistoryPage(doc->title))
        LYCopyDocument(&forward_history[nforward++], doc);
}

void LYClearForward(void)
{
    while (nforward)
        discard_forward_entry();
}

static void append_history(const document *doc)
{
    histstruct *entry;

    if (nhist >= MAXHIST)
        return;
    entry = &history[nhist++];
    entry->link = doc->link;
    entry->page = doc->line;
    entry->title = NULL;
    StrAllocCopy(entry->title, doc->title);
    entry->address = NULL;
    StrAllocCopy(entry->address, doc->address);
    entry->post_data = NULL;
    StrAllocCopy(entry->post_data, doc->post_data);
    entry->post_content_type = NULL;
    StrAllocCopy(entry->post_content_type, doc->post_content_type);
    entry->isHEAD = doc->isHEAD;
    if (TRACE)
        fprintf(stderr, "\npush: address:%s\n      title:%s\n", doc->address, doc->title);
}

void LYCommitForward(const document *doc)
{
    if (nforward) {
        /* Preserve the exact back step even if the same URL occurs twice. */
        if (doc->address && *doc->address && LYHistoryPage(doc->title))
            append_history(doc);
        discard_forward_entry();
    }
}

/*
 * push the current filename, link and line number onto the history list
 */

PUBLIC void push ARGS1(document *,doc)
{

    if( *doc->address == '\0')  /* dont push null file names */
	return;

    /* don't push the history, download, or printer lists */
    if(!strcmp(doc->title, HISTORY_PAGE_TITLE) ||
		!strcmp(doc->title, PRINT_OPTIONS_TITLE) ||
		!strcmp(doc->title, DOWNLOAD_OPTIONS_TITLE) )
	return;

#ifdef DIRED_SUPPORT
    if(!strcmp(doc->title, DIRED_MENU_TITLE) ||
		!strcmp(doc->title, UPLOAD_OPTIONS_TITLE) ||
                !strcmp(doc->title, PERMIT_OPTIONS_TITLE))
	return;
#endif

    /* Each visit has its own scroll position and selected link. */
    append_history(doc);
}


/*
 * pop the previous filename, link and line number from the history list
 */
PUBLIC void pop ARGS1(document *,doc)
{
 
    if (nhist>0) {
	nhist--;
	doc->link = history[nhist].link;
	doc->line = history[nhist].page;
	free_and_clear(&doc->title);
	doc->title = history[nhist].title;    /* will be freed later */
	free_and_clear(&doc->address);
	doc->address = history[nhist].address;  /* will be freed later */
	free_and_clear(&doc->post_data);
	doc->post_data = history[nhist].post_data;
	free_and_clear(&doc->post_content_type);
	doc->post_content_type = history[nhist].post_content_type;
	doc->isHEAD = history[nhist].isHEAD;

        if(TRACE)
	    fprintf(stderr,"pop: address:%s\n     title:%s\n",
						doc->address,doc->title);

    }
}

/*
 * pop the specified hist entry, link and line number from the history list
 * but don't actually remove the entry, just return it.
 * this procedure is badly named :)
 */
PUBLIC void pop_num ARGS2(int,number, document *,doc)
{
    if (nhist >= number) {
	doc->link = history[number].link;
	doc->line = history[number].page;
	StrAllocCopy(doc->title, history[number].title);
	StrAllocCopy(doc->address, history[number].address);
	StrAllocCopy(doc->post_data, history[number].post_data);
	StrAllocCopy(doc->post_content_type, history[number].post_content_type);
	doc->link = history[number].isHEAD;
    }
}

/*
 * This procedure outputs the history buffer into a temporary file
 *  
 */

PUBLIC void showhistory ARGS1(char **,newfile)
{
	int x=0;
        static char *tmpfile=NULL;
	static char hist_filename[256];
	FILE *fp0;

	if(tmpfile == NULL) {
	    tmpfile = (char *) malloc(128);
	    if (!tmpfile)
	        outofmem(__FILE__, "showhistory");
	    tempname(tmpfile,NEW_FILE);
#ifndef VMS
	} 
#else
	} else {
	    remove(tmpfile);  /* put VMS code to remove duplicates here */
	}
#endif /* VMS */

	if((fp0 = fopen(tmpfile,"w")) == NULL) {
		perror("Trying to open history file\n");
		exit(-1);
	}

	/* make the file a URL now */
#if defined(VMS) || defined (AMIGA)
	sprintf(hist_filename,"file://localhost/%s",tmpfile);
#else
	sprintf(hist_filename,"file://localhost%s",tmpfile);
#endif /* VMS */
	StrAllocCopy(*newfile, hist_filename);
	LYforce_HTML_mode=TRUE; /* force this file to be HTML */
	LYforce_no_cache=TRUE; /* force this file to be new */

	fprintf(fp0,"<head>\n<title>%s</title>\n</head>\n<body>\n",
							HISTORY_PAGE_TITLE);

	fprintf(fp0,"<h1>You have reached the History Page</h1>\n");
	fprintf(fp0,"<h2>%s</h2>\n<pre>", LYNX_DISPLAY_NAME);
        for(x=nhist-1; x >= 0; x--) {	

		/* the number of the document in the hist stack
		 * and its name in a link
		 */
	   fprintf(fp0,
		"  %d. You selected:  <a href=\"LYNXHIST:%d\">%s</a>\n", 
		x, x,
	       (history[x].title!=NULL ? history[x].title : "no title"));
	}

	fprintf(fp0,"</pre>\n</body>\n");

	fclose(fp0);

}

/* 
 * this is a kludge to make the history page seem like any other type of file
 * since more info is needed than can be provided by the normal link structure
 * I saved out the history number to a special URL
 * 
 * the info looks like:
 *  LYNXHIST:#
 */


PUBLIC void historytarget ARGS1(document *,newdoc)
{
    int number = atoi(newdoc->address+9);

    pop_num(number, newdoc);    

    if(number != 0)
	StrAllocCat(newdoc->title," (From History)");
}
