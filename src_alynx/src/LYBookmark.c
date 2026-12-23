#include "HTUtils.h"
#include "tcp.h"
#include "LYUtils.h"
#include "LYStrings.h"
#include "LYBookmark.h"
#include "LYGlobalDefs.h"
#include "LYSignal.h"
#include "LYSystem.h"
#include "LYKeymap.h"

#ifdef VMS
#include <nam.h>
#endif /* VMS */

#include "LYLeaks.h"

PRIVATE BOOLEAN is_mosaic_hotlist=FALSE;
PRIVATE char * convert_mosaic_bookmark_file PARAMS((char *filename_buffer));

/* tries to open the bookmark file for reading.
 * if successful the file is closed and the filename
 * is returned and the URL is given in name
 */
PUBLIC char * get_bookmark_filename ARGS2(char **,URL, BOOLEAN,require_content)
{
    static char filename_buffer[256];
    char string_buffer[256];
    char *name = filename_buffer;
    FILE *fp = NULL;

    if (!bookmark_page || !*bookmark_page) {
	if (require_content)
	    return NULL;
	sprintf(string_buffer,
		"Bookmark file is not defined. Use %s to see options.",
		key_for_func(LYK_OPTIONS));
	_statusline(string_buffer);
	sleep(AlertSecs);
	return(NULL);
    }

    /* see if it is in the home path */
#ifndef AMIGA
#ifdef VMS
    sprintf(filename_buffer,"sys$login:%s", bookmark_page);
#else
    sprintf(filename_buffer,"%s/%s",getenv("HOME"), bookmark_page);
#endif /* VMS */
#else /* AMIGA */
    {
	const char *home = getenv("HOME");

	if (home && strlen(home) < sizeof(filename_buffer)) {
	    strcpy(filename_buffer, home);
	    if (AddPart(filename_buffer, bookmark_page, sizeof(filename_buffer)))
		fp = fopen(filename_buffer, "r");
	}
    }
#endif

#ifndef AMIGA
    if((fp = fopen(filename_buffer,"r")) != NULL) {
	goto success;
    }
#else
    if (fp != NULL)
	goto success;
#endif

    /* see if we can open it raw */
    if (strlen(bookmark_page) < sizeof(filename_buffer) &&
        (fp = fopen(bookmark_page,"r")) != NULL) {
	strcpy(filename_buffer, bookmark_page);
	goto success;
    } 

    /* failure */
    return(NULL);

success:
    if (require_content) {
	int c;

	do {
	    c = fgetc(fp);
	} while (c != EOF && isspace((unsigned char)c));
	if (c == EOF) {
	    fclose(fp);
	    return NULL;
	}
	rewind(fp);
    }
    /* we now have the file open.  Check if it is a mosaic
     * hotlist
     */
    if(fgets(string_buffer, 255, fp) &&
		!strncmp(string_buffer, "ncsa-xmosaic-hotlist-format-1", 29)) {
	/* it is a mosaic hotlist file */
	is_mosaic_hotlist=TRUE;
	fclose(fp);
	name = convert_mosaic_bookmark_file(filename_buffer);
	if (require_content && !*name)
	    return NULL;
    } else {
	fclose(fp);
	is_mosaic_hotlist=FALSE;
    }
#if defined(AMIGA) && defined(ALYNX_GCC_COMPAT_H)
    LYAmigaFileURL(URL, name);
#else
#if defined(VMS) || defined(AMIGA)
    StrAllocCopy(*URL, "file://localhost/");
#else
    StrAllocCopy(*URL, "file://localhost");
#endif /* VMS */
    StrAllocCat(*URL, name);
#endif
    return(filename_buffer);  /* bookmark file exists */

} /* big end */

PRIVATE char * convert_mosaic_bookmark_file ARGS1(char *,filename_buffer)
{
    static char *newfile=NULL;
    FILE *fp, *nfp;
    char buf[BUFSIZ];
    int line= -2;
    char *endline;

    if(newfile == NULL) {
	newfile = (char *) malloc(128);
	if (!newfile)
	    outofmem(__FILE__, "convert_mosaic_bookmark_file");
        tempname(newfile, NEW_FILE);
#ifndef VMS
    } /* otherwise reuse the existing tempfile */
#else
    } else {
        remove(newfile);   /* put VMS code to remove duplicates here */
    }
#endif /* VMS */


    if((nfp = fopen(newfile, "w")) == NULL) {
	_statusline(
		"Unable to open tempfile for X Mosaic hotlist conversion.");
	sleep(AlertSecs);
	return ("");
    }

    if((fp = fopen(filename_buffer, "r")) == NULL)
	return ("");  /* should always open */

    fprintf(nfp,"<head>\n<title>%s</title>\n</head>\n",MOSAIC_BOOKMARK_TITLE);
    fprintf(nfp,"\
     This file is an HTML representation of the X Mosaic hotlist file.\n\
     Outdated or invalid links may be removed by using the\n\
     remove bookmark command, it is usually the 'R' key but may have\n\
     been remapped by you or your system administrator.\n\n<p>\n<ol>\n");

    while (fgets(buf, sizeof(buf), fp) != NULL) {
	if(line >= 0) {
	    endline = &buf[strlen(buf)-1];
	    if(*endline == '\n')
		*endline = '\0';
	    if((line % 2) == 0) { /* even lines */
		if(*buf != '\0') {
		    strtok(buf," "); /* kill everything after the space */
	            fprintf(nfp,"<LI><a href=\"%s\">",buf); /* the URL */
		}
	    } else { /* odd lines */
	        fprintf(nfp,"%s</a>\n",buf);  /* the title */
	    }
	} 
	/* else - ignore the line (this gets rid of first two lines) */
	line++;
    }
    fclose(nfp);
    fclose(fp);
    return(newfile);
}

PUBLIC void save_bookmark_link ARGS2(char *,address, char *,title)
{
	FILE *fp;
	BOOLEAN first_time=FALSE;
	char * filename;
	char * bookmark_URL=NULL;
	char filename_buffer[256];
	char * Title=NULL;
	char *cp, *cp1;

	filename = get_bookmark_filename(&bookmark_URL, FALSE);
	if(bookmark_URL)
	    free(bookmark_URL); /* don't need it */
	if (!bookmark_page || !*bookmark_page)
	    return;

	/*
	 * Allow user to change the title. - FM
	 */
	filename_buffer[255] = '\0';
	LYstrncpy(filename_buffer, title, 255);
	convert_to_spaces(filename_buffer);
	_statusline("Title: "); 
	LYgetstr(filename_buffer, VISIBLE, sizeof(filename_buffer), NORECALL);
	if (*filename_buffer == '\0') {
	    _statusline("Cancelled!");
	    sleep(MessageSecs);
	    return;
	}
	if ((cp=strchr(filename_buffer, '<')) != NULL) {
	    *cp = '\0';
	    StrAllocCopy(Title, filename_buffer);
	    StrAllocCat(Title, "&lt;");
	    *cp = '<';
	    cp1 = (cp+1);
	    while ((cp=strchr(cp1, '<')) != NULL) {
	        *cp = '\0';
		StrAllocCat(Title, cp1);
		StrAllocCat(Title, "&lt;");
		*cp = '<';
		cp1 = (cp+1);
	    }
	    StrAllocCat(Title, cp1);
	} else {
	    StrAllocCopy(Title, filename_buffer);
	}

	if(filename == NULL) {
	    first_time= TRUE;
	    /* try in the home directory first */
#ifdef VMS
    	    sprintf(filename_buffer,"sys$login:%s", bookmark_page);
#else
#ifndef AMIGA
    	    sprintf(filename_buffer,"%s/%s",getenv("HOME"), bookmark_page);
#else
	    strcpy(filename_buffer,getenv("HOME"));
	    AddPart(filename_buffer,bookmark_page,256);
#endif
#endif /* VMS */
    	    if((fp = fopen(filename_buffer,"w")) == NULL) {
		/* try it raw */
    		if((fp = fopen(bookmark_page,"r")) == NULL) {
	            _statusline("ERROR - unable to open bookmark file.");
	            sleep(AlertSecs);
	            return;
		}
	    }

	} else {
	    if((fp = fopen(filename,"a+")) == NULL) {
	       _statusline("ERROR - unable to open bookmark file.");
	       sleep(AlertSecs);
	       return;
	    }
	}

	if(first_time) {
	    fprintf(fp,"<head>\n<title>%s</title>\n</head>\n",BOOKMARK_TITLE);
	    fprintf(fp,"\
     You can delete links using the new remove bookmark command.\n\
     it is usually the 'R' key but may have been remapped by you or\n\
     your system administrator.<br>\n\
     This file may also be edited with a standard text editor.\n\
     Outdated or invalid links may be removed by simply deleting\n\
     the line the link appears on in this file.\n\
     Please refer to the Lynx documentation or help files\n\
     for the HTML link syntax.\n\n<p>\n<ol>\n");
	}

	if(is_mosaic_hotlist) {
	    time_t NowTime = time (NULL);
	    char *TimeString = (char *)ctime (&NowTime);
		/* TimeString has a \n at the end */
	    fprintf(fp,"%s %s%s\n", address, TimeString, Title);
	} else {
	    fprintf(fp,"<LI><a href=\"%s\">%s</a>\n",address, Title);
	}

	fclose(fp);
	if (Title)
	    free(Title);

	_statusline("Done!");
	sleep(MessageSecs);
}
	
PUBLIC void remove_bookmark_link ARGS1(int,cur)
    {
        FILE *fp, *nfp;
        char buf[BUFSIZ];
        int n;
#ifdef VMS
	char newfile[NAM$C_MAXRSS+12];
#else
	char newfile[128];
	struct stat stat_buf;
	mode_t mode;
#endif /* VMS */
        char *filename;
        char *URL=0;

#ifdef AMIGA
	int renameXdev(char *, char *);
#endif
        if(TRACE)
	    fprintf(stderr,"remove_bookmark_link: deleting link number: %d\n",
									  cur);

	filename = get_bookmark_filename(&URL, FALSE);
	if(URL)
	   free(URL); /* don't need it */
	if (!bookmark_page || !*bookmark_page)
	    return;

	if((!filename) || (fp=fopen(filename, "r")) == NULL) {
		_statusline(
			"Unable to open bookmark file for deletion of link.");
		sleep(AlertSecs);
		return;
	}

#ifdef VMS
	sprintf(newfile, "%s-%d", filename, getpid());
#else
        tempname(newfile, NEW_FILE);
#endif /* VMS */
        if((nfp = fopen(newfile, "w")) == NULL)	{
		fclose(fp);
#ifdef VMS
		_statusline(
			"Unable to open scratch file for deletion of link.");
#else
		_statusline(
			"Unable to open temporary file for deletion of link.");
#endif /* VMS */
		sleep(AlertSecs);
		return;
	}

#ifndef VMS
	/*
	 * Explicitly preserve bookmark file mode on Unix. - DSL
	 */
	if (stat(filename,&stat_buf) == 0) {
		mode = ((stat_buf.st_mode & 0777) | 0600);
		(void) fclose(nfp);
		nfp = NULL;
		(void) chmod(newfile, mode);
		if ((nfp = fopen(newfile, "a")) == NULL) {
			(void) fclose(fp);
			_statusline(
		     "Unable to reopen temporary file for deletion of link.");
			sleep(AlertSecs);
			return;
		};
	}
#endif /* !VMS */

	if(is_mosaic_hotlist) {
	    int del_line = cur*2;  /* two lines per entry */
	    n = -3;  /* skip past cookie and name lines */
            while (fgets(buf, sizeof(buf), fp) != NULL) {
		n++;
		if(n == del_line || n == del_line+1) 
		    continue;  /* remove two lines */
                if (fputs(buf, nfp) == EOF)
                        goto failure;
	    }

	} else {
	    char *cp;
	    BOOLEAN retain;
	    int seen;

            n = -1;
            while (fgets(buf, sizeof(buf), fp) != NULL) {
		retain = TRUE;
		seen = 0;
		cp = buf;
                while (n < cur && (cp = LYstrstr(cp, "<a"))) {
		    seen++;
                    if (++n == cur) {
			if (seen != 1 || !LYstrstr(buf, "</a>") ||
			    LYstrstr(cp+1, "<a")) {
				_statusline(
		     "Link is not by itself all on one line in bookmark file.");
				sleep(AlertSecs);
				goto failure;
			}
			if(TRACE)
	    		    fprintf(stderr,
				"remove_bookmark_link: skipping link %d\n", n);
                        retain = FALSE;
		    }
		    cp += 2;
                }
                if (retain && fputs(buf, nfp) == EOF)
                    goto failure;
            }
	}

     	if(TRACE)
	    fprintf(stderr,"remove_bookmark_link: files: %s %s\n",
							newfile, filename);

	fclose(fp);
	fp = NULL;
	fclose(nfp);
	nfp = NULL;

#ifndef AMIGA 	
	if(rename(newfile, filename) != -1) {
#else
	if(renameXdev(newfile, filename) != -1) {
#endif

#ifdef VMS
		char VMSfilename[256];
		/* purge lower version of file */
		sprintf(VMSfilename, "%s;-1", filename);
        	while (remove(VMSfilename) == 0) ;
		/* reset version number */
		sprintf(VMSfilename, "%s;1", filename);
		rename(filename, VMSfilename);
#endif
                return;
	} else {
#ifndef VMS
		/*	Rename won't work across file systems.
		 *	Check if this is the case and do something appropriate.
		 *	Used to be ODD_RENAME
		 */
		if(errno == EXDEV)	{
			char buffer[2048];
#ifndef AMIGA
			sprintf(buffer, "%s %s %s", MV_PATH, newfile, filename);
#else
			sprintf(buffer, "copy %s %s quiet", newfile, filename);
#endif
			system(buffer);
			return;
		}
#endif /* !VMS */

#ifdef VMS
		_statusline("Error renaming scratch file.");
#else
		_statusline("Error renaming temporary file.");
#endif /* VMS */
		if(TRACE)
			perror("renaming the file");
	    	sleep(AlertSecs);
	}
	   
      failure:
        _statusline("Bookmark deletion failed.");
        sleep(AlertSecs);
	if(nfp != NULL)	{
		fclose(nfp);
	}
	if(fp != NULL)	{
        	fclose(fp);
	}
#ifdef SCO
	unlink(newfile);
#else
        remove(newfile);
#endif /* SCO */
    }

