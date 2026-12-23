#include "HTUtils.h"
#include "tcp.h"
#include "HTAlert.h"
#include "LYCurses.h"
#include "LYUtils.h"
#include "LYGlobalDefs.h"
#include "LYSignal.h"
#include "LYStrings.h"
#include "LYClean.h"
#include "LYGetFile.h"
#include "LYDownload.h"
#include "LYSystem.h"

#include "LYexit.h"
#include "LYLeaks.h"
#if defined(AMIGA) && defined(ALYNX_GCC_COMPAT_H) && !defined(AMMSONLY)
#include "native_ui.h"
#endif

#if defined(AMIGA) && defined(ALYNX_GCC_COMPAT_H)
#define DOWNLOAD_PATH_SIZE 1024

static const char default_download_drawer[] = "RAM:";
static const char **download_drawers;
static int download_drawer_count;

void LYAddDownloadDir(const char *drawer)
{
    const char **drawers;
    char *copy;
    while (isspace((unsigned char)*drawer))
        ++drawer;
    if (!*drawer)
        return;
    drawers = realloc(download_drawers, (download_drawer_count + 1) * sizeof(*drawers));
    copy = strdup(drawer);
    if (!drawers || !copy)
        outofmem(__FILE__, "LYAddDownloadDir");
    drawers[download_drawer_count++] = copy;
    download_drawers = drawers;
}

static const char *download_drawer_at(int index)
{
    if (!download_drawer_count && index == 0)
        return default_download_drawer;
    return index < download_drawer_count ? download_drawers[index] : NULL;
}

static void download_message(const char *format, const char *path, int warning)
{
    char message[256];
    snprintf(message, sizeof(message), format, path);
    _statusline(message);
    if (warning)
        LYPauseForWarning(MessageSecs);
    else
        sleep(MessageSecs);
}

static int temp_download_file(const char *destination, char *path)
{
    size_t drawer_length = (const char *)FilePart(destination) - destination;

    memcpy(path, destination, drawer_length);
    strcpy(path + drawer_length, "ALynx-XXXXXX");
    return mkstemp(path);
}

static int stage_download(const char *source, const char *destination, char *partial)
{
    FILE *input = fopen(source, "rb");
    FILE *output;
    char buffer[4096];
    size_t length;
    int fd, ok = 0;

    if (!input)
        return 0;
    REQoff();
    fd = temp_download_file(destination, partial);
    REQon();
    if (fd >= 0) {
        output = fdopen(fd, "wb");
        if (output) {
            while ((length = fread(buffer, 1, sizeof(buffer), input)) != 0)
                if (fwrite(buffer, 1, length, output) != length)
                    break;
            ok = length == 0 && !ferror(input) && !ferror(output);
            if (fclose(output) != 0)
                ok = 0;
        } else {
            close(fd);
        }
        if (!ok)
            remove(partial);
    }
    fclose(input);
    return ok;
}

static int finish_download(const char *partial, const char *destination, int replacing)
{
    char backup[DOWNLOAD_PATH_SIZE + 16];
    int fd;

    if (!replacing)
        return Rename(partial, destination) != 0;
    fd = temp_download_file(destination, backup);
    if (fd < 0)
        return 0;
    close(fd);
    if (remove(backup) != 0 || !Rename(destination, backup))
        return 0;
    if (!Rename(partial, destination)) {
        if (!Rename(backup, destination)) {
            download_message("Save failed; original kept at %s", backup, TRUE);
            return -1;
        }
        return 0;
    }
    if (!DeleteFile(backup))
        download_message("Saved; backup retained at %s", backup, TRUE);
    return 1;
}

static BOOLEAN save_download(const char *source, const char *suggested, int method)
{
    char destination[DOWNLOAD_PATH_SIZE];
    char partial[DOWNLOAD_PATH_SIZE + 16];
    const char *filename = suggested ? (const char *)FilePart(suggested) : "";
    struct stat info;
    int exists, status;

    if (method == -1) {
#ifndef AMMSONLY
        if (NativeConsoleActive()) {
            status = NativeDownloadPath(default_download_drawer, filename,
                                        destination, sizeof(destination));
            if (status <= 0) {
                if (status < 0)
                    download_message("Could not choose a save path for %s", filename, TRUE);
                return FALSE;
            }
        } else
#endif
        {
            snprintf(destination, sizeof(destination), "%s%s", default_download_drawer, filename);
            _statusline("Save as: ");
            if (LYgetstr(destination, VISIBLE, sizeof(destination), NORECALL) < 0 ||
                !*destination)
                return FALSE;
        }
    } else {
        int index = -(method + 2);
        const char *setting = download_drawer_at(index);
        const char *drawer;
        char name[256];

        if (!setting)
            return FALSE;
        drawer = *setting == '$' ? getenv(setting + 1) : setting;
        REQoff();
        status = drawer && *drawer ? stat(drawer, &info) : -1;
        REQon();
        if (status != 0 || !S_ISDIR(info.st_mode) || strlen(drawer) >= sizeof(destination)) {
            download_message("Download drawer unavailable: %s", drawer && *drawer ? drawer : setting, TRUE);
            return FALSE;
        }
        strcpy(destination, drawer);
        snprintf(name, sizeof(name), "%s", filename);
        _statusline("Enter a filename: ");
        if (LYgetstr(name, VISIBLE, sizeof(name), NORECALL) < 0 || !*name)
            return FALSE;
        if (!*FilePart(name) || !AddPart(destination, FilePart(name), sizeof(destination))) {
            download_message("Invalid download filename: %s", name, TRUE);
            return FALSE;
        }
    }

    filename = (const char *)FilePart(destination);
    if (!*filename || ((no_dotfiles || !show_dotfiles) && *filename == '.')) {
        download_message("Invalid download filename: %s", destination, TRUE);
        return FALSE;
    }
    REQoff();
    exists = stat(destination, &info) == 0;
    REQon();
    if (exists && !S_ISREG(info.st_mode)) {
        download_message("This is not a file: %s", destination, TRUE);
        return FALSE;
    }
    if (exists) {
        _statusline("File exists. Overwrite? (y/n)");
        if (TOUPPER(LYgetch()) != 'Y')
            return FALSE;
    }
    if (!stage_download(source, destination, partial)) {
        download_message("Could not save to %s", destination, TRUE);
        return FALSE;
    }
    status = finish_download(partial, destination, exists);
    if (status <= 0) {
        remove(partial);
        if (status == 0)
            download_message("Could not save to %s", destination, TRUE);
        return FALSE;
    }
    download_message("Saved to %s", destination, FALSE);
    return TRUE;
}

static void write_download_drawer(FILE *fp, const char *drawer)
{
    for (; *drawer; ++drawer) {
        if (*drawer == '&')
            fputs("&amp;", fp);
        else if (*drawer == '<')
            fputs("&lt;", fp);
        else if (*drawer == '>')
            fputs("&gt;", fp);
        else
            fputc(*drawer, fp);
    }
}
#endif

/*
 *  LYDownload takes a URL and downloads it using a user selected
 *  download program. Return TRUE when the browser should go back.
 */

/* it parses an incoming link that looks like
 *
 *  LYNXDOWNLOAD://Method=<#>/File=<STRING>/SugFile=<STRING>
 */

#ifdef VMS
#define COPY_COMMAND "copy/nolog/noconf %s %s"
#endif /* VMS */

PUBLIC BOOLEAN LYDownload ARGS1(char *,line)
{
    char *method, *file, *sug_file=0;
    int method_number;
    int count;
    char buffer[256];
    char command[256];
    char *cp;
    lynx_html_item_type *download_command=0;
#if !defined(AMIGA) || !defined(ALYNX_GCC_COMPAT_H)
    int c;
    FILE *fp;
#endif
#ifdef VMS
    extern BOOLEAN HadVMSInterrupt;
#endif /* VMS */

    /* parse out the sug_file, Method and the File */
    if((sug_file = (char *)strstr(line, "SugFile=")) != NULL) {
	*(sug_file-1) = '\0';
        /* go past "SugFile=" */
        sug_file+=8;
    }
	

    if((file = (char *)strstr(line, "File=")) == NULL)
	goto failed;
    *(file-1) = '\0';
    /* go past "File=" */
    file+=5;

#ifdef DIRED_SUPPORT
    if(!strncmp(file,"file://localhost",16))
        file += 16;
    else if(!strncmp(file,"file:",5))
        file += 5;
    HTUnEscape(file);
#endif

    if((method = (char *)strstr(line, "Method=")) == NULL)
	goto failed;
    /* go past "Method=" */
    method+=7;
    method_number = atoi(method);
 

    if(method_number < 0) {
#if defined(AMIGA) && defined(ALYNX_GCC_COMPAT_H)
        if (no_disk_save || child_lynx)
            goto failed;
        return save_download(file, sug_file, method_number);
#else
	/* write to local file */
	_statusline("Enter a filename: ");
retry:	
	if(sug_file)
	   strcpy(buffer,sug_file);
	else
	   *buffer = '\0';
	if(LYgetstr(buffer, VISIBLE, sizeof(buffer), NORECALL) == -1 ||
	    *buffer == '\0')
	   goto cancelled;

#ifdef AMIGA
	if (filenameaintsecure(buffer)) goto failed;
	if (!adddir(buffer,DOWNLOAD_DIR)) goto failed;
#endif 

	if (no_dotfiles || !show_dotfiles) {
	  if (*buffer == '.' ||
#ifdef VMS
	      ((cp = strrchr(buffer, ':')) && *(cp+1) == '.') ||
	      ((cp = strrchr(buffer, ']')) && *(cp+1) == '.') ||
#endif /* VMS */
	      ((cp = strrchr(buffer, '/')) && *(cp+1) == '.')) {
		HTAlert("File name may not begin with dot.");
		_statusline("Enter a new filename: ");
		goto retry;
	  }
	}
#ifdef VMS
	if (buffer[0] != '/' && strchr(buffer, ':') == NULL) {
	    strcpy(command, "sys$disk:");
	    if (strchr(buffer, ']') == NULL)
	        strcat(command, "[]");
	    strcat(command, buffer);
	    strcpy(buffer, command);
	}
#endif /* VMS */

	/* see if it already exists */
	if((fp = fopen(buffer,"r")) != NULL) {
	    fclose(fp);

#ifdef VMS
            _statusline("File exists. Create higher version? (y/n)");
#else
            _statusline("File exists. Overwrite? (y/n)");
#endif /* VMS */
	    c = 0;
	    while(TOUPPER(c)!='Y' && TOUPPER(c)!='N' && c != 7 && c != 3)
 	        c = LYgetch();
#ifdef VMS
	    if(HadVMSInterrupt) {
	        HadVMSInterrupt = FALSE;
		return FALSE;
	    }
#endif /* VMS */

	    if(c == 7 || c == 3) { /* Control-G or Control-C */
		goto cancelled;
	    }

	    if(TOUPPER(c) == 'N') {
		_statusline("Enter a new filename: ");
		goto retry;
	    }
	}

	/* see if we can write to it */
	if((fp = fopen(buffer,"w")) != NULL) {
	    fclose(fp);
#ifdef SCO
	    unlink(buffer);
#else
	    remove(buffer);
#endif /* SCO */
	} else {
	    HTAlert("Cannot write to file.");
	    _statusline("Enter a new filename: ");
	    goto retry;
	}

	_statusline("Saving.....");
	sleep(InfoSecs);
#ifdef VMS
	/*
	 * Try rename() first. - FM
	 */
	if(TRACE)
	    fprintf(stderr,"command: rename(%s,%s)\n",file,buffer);
	if (rename(file,buffer)) {
	    /*
	     * Failed.  Use spawned COPY_COMMAND. - FM
	     */
	    sprintf(command,COPY_COMMAND,file,buffer);
	    if(TRACE)
	        fprintf(stderr,"FAILED!\ncommand: %s\n",command);
	    system(command);
	} else {
	    /*
	     * We don't have the temporary file (it was renamed to
	     * a permanent file), so return to the previous page.
	     */
	    return TRUE;
	}
#else
	cp = quote_pathname(buffer); /* to prevent spoofing of the shell */
	sprintf(command,"%s %s %s", COPY_PATH,file,cp);
	free(cp);
	if(TRACE)
	    fprintf(stderr,"command: %s\n",command);
	system(command);
#endif /* VMS */

#endif
    } else {

	/* use configured download commands */

	buffer[0] = '\0';
        for(count=0, download_command=downloaders; download_command && count < method_number;
       			    count++, download_command = download_command->next)
	    ; /* null body */
        if (!download_command)
            goto failed;

	/* commands have the form "command %s [etc]"
	 * where %s is the filename
	 */
        if(download_command->command != NULL) {
		
	    /* check for two '%s' and ask for the local filename if
	     * there is
	     */
	    char *first_s = strstr(download_command->command, "%s");
	    if(first_s && strstr(first_s+1, "%s")) {
		_statusline("Enter a filename: ");
	again:	strcpy(buffer,sug_file);
		if (LYgetstr(buffer, VISIBLE,
			     sizeof(buffer), NORECALL) == -1 ||
		    *buffer == '\0')
		    goto cancelled;
	        if (no_dotfiles || !show_dotfiles) {
		    if (*buffer == '.' ||
#ifdef VMS
		       ((cp = strrchr(buffer, ':')) && *(cp+1) == '.') ||
		       ((cp = strrchr(buffer, ']')) && *(cp+1) == '.') ||
#endif /* VMS */
		       ((cp = strrchr(buffer, '/')) && *(cp+1) == '.')) {
		        HTAlert("File name may not begin with dot.");
			_statusline("Enter a new filename: ");
		        goto again;
		    }
	        }
	    }

	    /*  The following is considered a bug by the community.
	     *  If the command only takes one argument on the command
	     *  line, then the suggested file name is not used.
	     *  It actually is not a bug at all and does as it should,
	     *  putting both names on the command line.
	     */
#ifdef VMS
   	    sprintf(command,download_command->command,file,buffer);
#else
	    cp = quote_pathname(buffer); /* to prevent spoofing of the shell */
   	    sprintf(command,download_command->command,file,cp);
	    free(cp);
#endif /* VMS */

        } else {
            _statusline("ERROR! - download command is misconfigured.");
	    LYPauseForWarning(AlertSecs);
	    goto failed;
        }

        stop_curses();
#ifndef VMS
        signal(SIGINT, SIG_IGN);
#endif /* not VMS */
        if(TRACE)
            fprintf(stderr,"command: %s\n",command);
        system(command);
        fflush(stdout);
#ifndef VMS
        signal(SIGINT, cleanup_sig);
#endif /* not VMS */
        start_curses();
        /* don't remove(file); */
    }

    return FALSE;

failed:
    _statusline("Unable to download file.");
    LYPauseForWarning(AlertSecs);
    return FALSE;

cancelled:

    _statusline("Cancelling.");
    sleep(InfoSecs);
    return FALSE;

}	

/*
 * LYdownload_options writes out the current download choices to a file
 * so that the user can select printers in the same way that
 * they select all other links 
 * download links look like
 *  LYNXDOWNLOAD://Method=<#>/File=<STRING>/SugFile=<STRING>
 */

PUBLIC int LYdownload_options ARGS2(char **,newfile, char *,data_file)
{
    char download_filename[256];
    static char *tempfile=NULL;
    char *sug_filename=NULL;
    FILE *fp0;
    lynx_html_item_type *cur_download;
    char *last_slash;
    int count;

    if(!tempfile) {
	tempfile = (char *) malloc(128);
	if (!tempfile)
	    outofmem(__FILE__, "LYdownload_options");
        tempname(tempfile,NEW_FILE);
#ifndef VMS
    } 
#else
    } else {
        remove(tempfile);   /* put VMS code to remove duplicates here */
    }
#endif /* VMS */


    /* get a suggested filename */
    StrAllocCopy(sug_filename,*newfile);
    change_sug_filename(sug_filename);

    if((fp0 = fopen(tempfile,"w")) == NULL) {
        perror("Trying to open download options file\n");
        exit(-1);
    }

    /* make the file a URL now */
#if defined(VMS) || defined (AMIGA)
    sprintf(download_filename,"file://localhost/%s",tempfile);
#else
    sprintf(download_filename,"file://localhost%s",tempfile);
#endif /* VMS */
    StrAllocCopy(*newfile, download_filename);
    LYforce_no_cache = TRUE;  /* don't cache this doc */

    fprintf(fp0, "<head>\n<title>%s</title>\n</head>\n<body>\n",
    		 DOWNLOAD_OPTIONS_TITLE);

    fprintf(fp0,"<h1>Download Options (%s)</h1>\n",
    				       LYNX_DISPLAY_NAME);


    fputs("You have the following download choices.<br>\n", fp0);
    fputs("Please select one:<br>\n<pre>\n", fp0);

    if(!no_disk_save && !child_lynx)
#ifdef DIRED_SUPPORT
	/* disable save to disk option for local files */
	if (!lynx_edit_mode) 
#endif /* DIRED_SUPPORT */
#ifndef AMIGA
            fprintf(fp0,"   \
<a href=\"LYNXDOWNLOAD://Method=-1/File=%s/SugFile=%s\">Save to disk</a>\n",
						data_file, sug_filename);
#elif defined(ALYNX_GCC_COMPAT_H)
        {
            const char *drawer;
            fprintf(fp0, "   <a href=\"LYNXDOWNLOAD://Method=-1/File=%s/SugFile=%s\">"
                         "Save anywhere on disk...</a>\n", data_file, sug_filename);
            for (count = 0; (drawer = download_drawer_at(count)) != NULL; ++count) {
                fprintf(fp0, "   <a href=\"LYNXDOWNLOAD://Method=%d/File=%s/SugFile=%s\">Save to ",
                        -2 - count, data_file, sug_filename);
                write_download_drawer(fp0, drawer);
                fputs("</a>\n", fp0);
            }
        }
#else
            fprintf(fp0,"   \
<a href=\"LYNXDOWNLOAD://Method=-1/File=%s/SugFile=%s\">Save to %s</a>\n",
						data_file, sug_filename,(*DOWNLOAD_DIR) ? DOWNLOAD_DIR : (char *)getenv("HOME"));
#endif

#ifdef DIRED_SUPPORT
	else {}
#endif /* DIRED_SUPPORT */
    else
	fprintf(fp0,"   Save to disk disabled.\n");

    if(downloaders != NULL) {

        for(count=0, cur_download=downloaders; cur_download != NULL; 
			    cur_download = cur_download->next, count++) {

	    if(!no_download || cur_download->always_enabled) {
	        fprintf(fp0,"   \
<a href=\"LYNXDOWNLOAD://Method=%d/File=%s/SugFile=%s\">", 
				count,data_file,sug_filename);

		fprintf(fp0, (cur_download->name ? 
				cur_download->name : "No Name Given"));
		fprintf(fp0,"</a>\n");
	    }
	}
    }
#if !defined(AMIGA) || !defined(ALYNX_GCC_COMPAT_H)
    else {
	fprintf(fp0, "\n   \
No other download methods have been defined yet.  You may define\n   \
an unlimited number of download methods using the lynx.cfg file.\n");

    }
#endif
    fprintf(fp0, "</pre>\n</body>\n");
    fclose(fp0);

    /* free off temp copy */
    free(sug_filename);

    return(0);
}
