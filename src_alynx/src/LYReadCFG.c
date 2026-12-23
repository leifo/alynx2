#include "HTUtils.h"
#include "tcp.h"
#include "HTFile.h"
#include "LYUtils.h"
#include "LYStrings.h"
#include "LYStructs.h"
#include "LYGlobalDefs.h"
#include "LYCharSets.h"
#include "LYKeymap.h"
#include "LYJump.h"
#include "LYGetFile.h"
#include "LYReadCFG.h"
#include "LYCgi.h"
#ifdef DIRED_SUPPORT
#include "LYLocal.h"
#endif /* DIRED_SUPPORT */

#include "LYLeaks.h"
#if defined(ALYNX_GCC_COMPAT_H) && !defined(AMMSONLY)
#include "LYWebSearch.h"
#endif
#if defined(AMIGA) && defined(ALYNX_GCC_COMPAT_H)
#include "LYDownload.h"
#endif


PUBLIC BOOLEAN have_read_cfg=FALSE;
PUBLIC BOOLEAN LYUseNoviceLineTwo=TRUE;

#if defined(AMIGA) && defined(ALYNX_GCC_COMPAT_H)
static char *active_config_file;

static int write_homepage(FILE *input, FILE *output, const char *url)
{
    char buffer[501];
    int start = 1, replacing = 0, found = 0;
    const char *eol = "\n";

    while (fgets(buffer, sizeof(buffer), input)) {
        char *end = strchr(buffer, '\n');

        if (end)
            eol = end > buffer && end[-1] == '\r' ? "\r\n" : "\n";
        if (start) {
            replacing = !strncasecomp(buffer, "HOMEPAGE:", 9);
            if (replacing && !found) {
                if (fprintf(output, "HOMEPAGE:%s%s", url, eol) < 0)
                    return 0;
                found = 1;
            }
        }
        if (!replacing && fputs(buffer, output) < 0)
            return 0;
        start = end != NULL;
    }
    if (ferror(input))
        return 0;
    return found || fprintf(output, "%sHOMEPAGE:%s%s", start ? "" : eol, url, eol) >= 0;
}

int LYSaveHomepage(const char *url)
{
    const char pattern[] = "ALynx-XXXXXX";
    char *staging, *backup;
    size_t drawer_length, path_size;
    FILE *input, *output;
    int fd, ok = 0;

    if (!active_config_file || strlen(url) >= LY_HOMEPAGE_SIZE ||
        strpbrk(url, "\r\n"))
        return 0;
    input = fopen(active_config_file, "rb");
    if (!input)
        return 0;

    drawer_length = (const char *)FilePart(active_config_file) - active_config_file;
    path_size = drawer_length + sizeof(pattern);
    staging = malloc(2 * path_size);
    if (!staging) {
        fclose(input);
        return 0;
    }
    backup = staging + path_size;
    memcpy(staging, active_config_file, drawer_length);
    strcpy(staging + drawer_length, pattern);
    strcpy(backup, staging);

    fd = mkstemp(staging);
    if (fd < 0) {
        fclose(input);
        free(staging);
        return 0;
    }
    output = fdopen(fd, "wb");
    if (output) {
        ok = write_homepage(input, output, url);
        if (fclose(output) != 0)
            ok = 0;
    } else {
        close(fd);
    }
    fclose(input);

    if (ok) {
        /* AmigaDOS Rename cannot replace an existing destination. */
        ok = 0;
        fd = mkstemp(backup);
        if (fd >= 0) {
            close(fd);
            if (remove(backup) == 0 && Rename(active_config_file, backup)) {
                if (Rename(staging, active_config_file)) {
                    ok = 1;
                    DeleteFile(backup);
                } else if (!Rename(backup, active_config_file)) {
                    fprintf(stderr, "Original configuration kept at %s\n", backup);
                }
            }
        }
    }
    if (!ok)
        remove(staging);
    free(staging);
    return ok;
}
#endif

#ifndef AMIGA
#ifdef VMS
#define DISPLAY "DECW$DISPLAY"
#else
#define DISPLAY "DISPLAY"
#endif /* VMS */
#endif /* AMIGA */

PRIVATE int is_true ARGS1(char *,string)
{
   if(!strncasecomp(string,"TRUE",4))
	return(TRUE);
   else
	return(FALSE);
}

PRIVATE void add_item_to_list ARGS2(char *,buffer, lynx_html_item_type **,list_ptr)
{
   char *colon, *next_colon;
   lynx_html_item_type *cur_item, *prev_item;

   /* make a linked list */

   if(*list_ptr == NULL) {  /* first item */
      
      cur_item =(lynx_html_item_type *)calloc(sizeof(lynx_html_item_type),1);
      
      if(cur_item == NULL)
	perror("Out of memory in read_cfg");
      
      *list_ptr = cur_item;
      
   } else {
      
      /* find the last item */
      for(prev_item = *list_ptr; prev_item->next != NULL;
	  prev_item = prev_item->next)
	;  /* null body */
      
      cur_item = (lynx_html_item_type *)calloc(sizeof(lynx_html_item_type),1);
      
      if(cur_item == NULL)
	perror("Out of memory in read_cfg");
      else
	prev_item->next = cur_item;
   }
   
   cur_item->next = NULL;
   cur_item->name = NULL;
   cur_item->command = NULL;
   cur_item->always_enabled = FALSE;
   
   /* find first colon */
   colon = (char *)strchr(buffer,':');
   /* make sure it isn't escaped by a backslash */
   while(colon!=NULL && *(colon-1)=='\\')
     /* if it was escaped, try again */
     colon = (char *)strchr(colon+1,':');
   
   if(colon!=NULL) {

      cur_item->name = calloc((colon-buffer+1),sizeof(char));
      if(cur_item->name == NULL)
	perror("Out of memory in read_cfg");
      
      LYstrncpy(cur_item->name, buffer, colon-buffer);	
      
      remove_backslashes(cur_item->name);
      
      next_colon = (char *)strchr(colon+1,':');
      /* make sure it isn't escaped by a backslash */
      while(next_colon!=NULL && *(next_colon-1)=='\\')
	/* if it was escaped, try again */
	next_colon = (char *)strchr(next_colon+1,':');
      
      if(next_colon!=NULL) {
	 
	 cur_item->command = calloc(next_colon-colon, 
				       sizeof(char));
	 
	 if(cur_item->command == NULL)
	   perror("Out of memory in read_cfg");
	 
	 LYstrncpy(cur_item->command, colon+1, 
		   next_colon-(colon+1));
	 
	 remove_backslashes(cur_item->command);
	 
	 cur_item->always_enabled = is_true(next_colon+1);
      }
   }
}

PRIVATE void add_printer_to_list ARGS2(char *,buffer, lynx_printer_item_type **,list_ptr)
{
   char *colon, *next_colon;
   lynx_printer_item_type *cur_item, *prev_item;

   /* make a linked list */

   if(*list_ptr == NULL) {  /* first item */
      
      cur_item =(lynx_printer_item_type *)calloc(sizeof(lynx_printer_item_type),1);
      
      if(cur_item == NULL)
	perror("Out of memory in read_cfg");
      
      *list_ptr = cur_item;
      
   } else {
      
      /* find the last item */
      for(prev_item = *list_ptr; prev_item->next != NULL;
	  prev_item = prev_item->next)
	;  /* null body */
      
      cur_item = (lynx_printer_item_type *)calloc(sizeof(lynx_printer_item_type),1);
      
      if(cur_item == NULL)
	perror("Out of memory in read_cfg");
      else
	prev_item->next = cur_item;
   }
   
   cur_item->next = NULL;
   cur_item->name = NULL;
   cur_item->command = NULL;
   cur_item->always_enabled = FALSE;
   
   /* find first colon */
   colon = (char *)strchr(buffer,':');
   /* make sure it isn't escaped by a backslash */
   while(colon!=NULL && *(colon-1)=='\\')
     /* if it was escaped, try again */
     colon = (char *)strchr(colon+1,':');
   
   if(colon!=NULL) {

      cur_item->name = calloc((colon-buffer+1),sizeof(char));
      if(cur_item->name == NULL)
	perror("Out of memory in read_cfg");
      
      LYstrncpy(cur_item->name, buffer, colon-buffer);	
      
      remove_backslashes(cur_item->name);
      
      next_colon = (char *)strchr(colon+1,':');
      /* make sure it isn't escaped by a backslash */
      while(next_colon!=NULL && *(next_colon-1)=='\\')
	/* if it was escaped, try again */
	next_colon = (char *)strchr(next_colon+1,':');
      
      if(next_colon!=NULL) {
	 
	 cur_item->command = calloc(next_colon-colon, 
				       sizeof(char));
	 
	 if(cur_item->command == NULL)
	   perror("Out of memory in read_cfg");
	 
	 LYstrncpy(cur_item->command, colon+1, 
		   next_colon-(colon+1));
	 
	 remove_backslashes(cur_item->command);
	 
	 cur_item->always_enabled = is_true(next_colon+1);
      }
      next_colon = (char *)strchr(next_colon+1,':');

      if(next_colon!=NULL) {
        cur_item->pagelen = atoi(next_colon+1);
      } else {
        /* default to 66 lines */
        cur_item->pagelen = 66;
      }
   }
}

PUBLIC void read_cfg ARGS1(char *,cfg_filename)
{
    FILE *fp;
    char buffer[501];
    char temp[501];
    char *line_feed;
    int i;

    if (!cfg_filename || strlen(cfg_filename) == 0) {
	if(TRACE)
	    fprintf(stderr,"No filename following -cfg switch!\n");
	return;
    }

#ifdef AMIGA
    REQoff();
#endif
    if((fp = fopen(cfg_filename,"r")) == NULL) {
#ifdef AMIGA
	REQon();
#endif
	if(TRACE)
	    fprintf(stderr,"lynx.cfg file not found as %s\n",cfg_filename);
	return;
    }
#ifdef AMIGA
    REQon();
#endif

    have_read_cfg=TRUE;
#if defined(AMIGA) && defined(ALYNX_GCC_COMPAT_H)
    StrAllocCopy(active_config_file, cfg_filename);
#endif

    while(fgets(buffer, 500, fp) != NULL) {

	/* strip off \n at the end */
	if((line_feed = (char *)strchr(buffer,'\n')) != NULL)
	    *line_feed = '\0';
	
	/* strip off trailing white space */
	while (buffer[0] && isspace(buffer[strlen(buffer)-1]))
	    buffer[strlen(buffer)-1] = '\0';
	  
	if(buffer[0] == '#') {
	    /* nothing */

	} else if(buffer[0] == '\0') {
	    /* nothing */

        } else if(!strncasecomp(buffer,"SUFFIX:",7)) {
	    char *extention;
	    char *mime_type;

	    if(strlen(buffer) > 9) {
	        extention = buffer + 7;
	        if((mime_type = strchr(extention, ':')) != NULL) {
		    *mime_type++ = '\0';
		    HTSetSuffix(extention, mime_type, "binary", 1.0);
		}
	    }

        } else if(!strncasecomp(buffer,"VIEWER:",7)) {
	    char *mime_type;
	    char *viewer;
	    char *environment;

	    if(strlen(buffer) > 9) {
	        mime_type = buffer + 7;
	        if((viewer = strchr(mime_type, ':')) != NULL) {
		    *viewer++ = '\0';
		    environment = strrchr(viewer, ':');
		    if((environment != NULL) &&
		       (strlen(viewer) > 1) && *(environment-1) != '\\') {
			*environment++ = '\0';
			remove_backslashes(viewer);
			/* if environment equals xwindows then only
			 * assign the presentation if there is a display
			 * variable
			 */
#ifndef AMIGA
			if(!strcasecomp(environment,"XWINDOWS")) {
			    if(getenv(DISPLAY)) 
		      		HTSetPresentation(mime_type, viewer, 1.0, 	
								      3.0, 0.0);
			} else if(!strcasecomp(environment,"NON_XWINDOWS")) {
			    if(!getenv(DISPLAY)) 
		      		HTSetPresentation(mime_type, viewer, 1.0, 	
								      3.0, 0.0);
			} else 
#endif
			{
		            HTSetPresentation(mime_type, viewer, 1.0, 3.0, 0.0);
			}
		    } else {
		        remove_backslashes(viewer);
		        HTSetPresentation(mime_type, viewer,  1.0, 3.0, 0.0);
		    }
		} // WWW_CHKME Tue Aug 29 20:35:02 1995
	    }

        } else if(!strncasecomp(buffer,"KEYMAP:",7)) {
            char *key;
            char *func;
  
            key = buffer + 7;
            if ((func = strchr(key, ':')) != NULL)	{
                *func++ = '\0';
		/* Allow comments on the ends of key remapping lines. - DT */
            	if (!remap(key, strtok(func, " \t\n#")))
                    fprintf(stderr,
		    	    "key remapping of %s to %s failed\n",key,func);
		else if (!strcmp("TOGGLE_HELP", strtok(func, " \t\n#")))
		    LYUseNoviceLineTwo = FALSE;
	    }

	} else if(!strncasecomp(buffer,"GLOBAL_MAILCAP:",15)) {

	    StrAllocCopy(global_type_map, buffer+15);

	} else if(!strncasecomp(buffer,"GLOBAL_EXTENSION_MAP:",21)) {

	    StrAllocCopy(global_extension_map, buffer+21);

	} else if(!strncasecomp(buffer,"PERSONAL_MAILCAP:",17)) {

            StrAllocCopy(personal_type_map, buffer+17);

        } else if(!strncasecomp(buffer,"PERSONAL_EXTENSION_MAP:",23)) {

            StrAllocCopy(personal_extension_map, buffer+23);

	} else if(!strncasecomp(buffer,"CHARACTER_SET:",14)) {
	    for(i = 0; LYchar_set_names[i]; i++)
		if(!strncmp(buffer+14,LYchar_set_names[i],strlen(buffer+14)))
		{
		    current_char_set=i;
		    break;
		}

	} else if(!strncasecomp(buffer,"HOMEPAGE:",9)) {
	    char *value = buffer + 9;

	    while (isspace((unsigned char)*value))
		++value;
	    StrAllocCopy(homepage, *value ? value : NULL);

	} else if(!strncasecomp(buffer,"STARTFILE:",10)) {

	    StrAllocCopy(startfile, buffer+10);

	} else if(!strncasecomp(buffer,"HELPFILE:",9)) {

	    StrAllocCopy(helpfile, buffer+9);

	} else if(!strncasecomp(buffer,"DEFAULT_INDEX_FILE:",19)) {
	    StrAllocCopy(indexfile, buffer+19);

#if defined(EXEC_LINKS) || defined(EXEC_SCRIPTS)
	} else if(!strncasecomp(buffer,
				    "LOCAL_EXECUTION_LINKS_ALWAYS_ON:",32)) {
	    local_exec = is_true(buffer+32);

	} else if(!strncasecomp(buffer,
			    "LOCAL_EXECUTION_LINKS_ON_BUT_NOT_REMOTE:",40)) {
	    local_exec_on_local_files = is_true(buffer+40);
#endif /* defined(EXEC_LINKS) || defined(EXEC_SCRIPTS) */

	} else if(!strncasecomp(buffer,"MAIL_SYSTEM_ERROR_LOGGING:",26)) {
	    error_logging = is_true(buffer+26);

	} else if(!strncasecomp(buffer,"CHECKMAIL:",10)) {
	    check_mail = is_true(buffer+10);

#ifdef VMS
	} else if(!strncasecomp(buffer,"USE_FIXED_RECORDS:",18)) {
	    UseFixedRecords = is_true(buffer+18);
#endif /* VMS */

	} else if(!strncasecomp(buffer,"VI_KEYS_ALWAYS_ON:",18)) {
	    vi_keys = is_true(buffer+18);

	} else if(!strncasecomp(buffer,"EMACS_KEYS_ALWAYS_ON:",21)) {
	    emacs_keys = is_true(buffer+21);

	} else if(!strncasecomp(buffer,
			"DEFAULT_KEYPAD_MODE_IS_NUMBERS_AS_ARROWS:",41)) {
	    if(is_true(buffer+41))
		keypad_mode = NUMBERS_AS_ARROWS;
	    else
		keypad_mode = LINKS_ARE_NUMBERED;

	} else if(!strncasecomp(buffer,"CASE_SENSITIVE_ALWAYS_ON:",25)) {
	     case_sensitive = is_true(buffer+25);

	} else if(!strncasecomp(buffer,"DEFAULT_USER_MODE:",18)) {
		if(!strncasecomp(buffer+18,"NOVICE",5))
		   user_mode = NOVICE_MODE;
		else if(!strncasecomp(buffer+18,"INTER",5))
		   user_mode = INTERMEDIATE_MODE;
		else if(!strncasecomp(buffer+18,"ADVANCE",7))
		   user_mode = ADVANCED_MODE;

	} else if(!strncasecomp(buffer,"DEFAULT_BOOKMARK_FILE:",22)) {
		StrAllocCopy(bookmark_page,buffer+22);

	} else if(!system_editor && 
		  !strncasecomp(buffer,"DEFAULT_EDITOR:",15)) {
		StrAllocCopy(editor,buffer+15);

	} else if(!strncasecomp(buffer,"GOTOBUFFER:",11)) {
		goto_buffer = is_true(buffer+11);

#if defined(ALYNX_GCC_COMPAT_H) && !defined(AMMSONLY)
        } else if (!strncasecomp(buffer, "SEARCH:", 7)) {
            if (!LYWebSearchAdd(buffer + 7) && TRACE)
                fprintf(stderr, "Ignored search entry in %s\n", cfg_filename);
#endif
	} else if(!strncasecomp(buffer,"JUMPFILE:",9)) {
		if (!LYJumpInit(buffer)) {
		    if (TRACE)
		        fprintf(stderr, "Failed to register %s\n", buffer);
		}

	} else if(!strncasecomp(buffer,"JUMP_PROMPT:",12)) {
		StrAllocCopy(jumpprompt,buffer+12);

	} else if(!strncasecomp(buffer,"JUMPBUFFER:",11)) {
		jump_buffer = is_true(buffer+11);

	} else if(!strncasecomp(buffer,"NO_DOT_FILES:",13)) {
	    no_dotfiles = is_true(buffer+13);

	} else if(!strncasecomp(buffer,"MAKE_LINKS_FOR_ALL_IMAGES:",26)) {
	    clickable_images = is_true(buffer+26);

	} else if(!strncasecomp(buffer,"MAKE_PSEUDO_ALTS_FOR_INLINES:",29)) {
	    pseudo_inline_alts = is_true(buffer+29);

	} else if(!strncasecomp(buffer,"BOLD_HEADERS:",13)) {
		bold_headers = is_true(buffer+13);

	} else if(!strncasecomp(buffer,"BOLD_H1:",8)) {
		bold_H1 = is_true(buffer+8);

	} else if(!strncasecomp(buffer,"BOLD_NAME_ANCHORS:",18)) {
		bold_name_anchors = is_true(buffer+18);

 	} else if(!strncasecomp(buffer,"SYSTEM_EDITOR:",14)) {
		StrAllocCopy(editor,buffer+14);
 		system_editor = TRUE;

	} else if(!strncasecomp(buffer,"PREFERRED_LANGUAGE:",19)) {
		StrAllocCopy(language,buffer+19);

	} else if(!strncasecomp(buffer,"INEWS:",6)) {
		StrAllocCopy(inews_path,buffer+6);
		if (*inews_path == '\0' || !strcasecomp(inews_path,"none"))
		    no_newspost = TRUE;
		else
		    no_newspost = FALSE;

	} else if(!strncasecomp(buffer,"SYSTEM_MAIL:",12)) {
		StrAllocCopy(system_mail,buffer+12);

#ifdef VMS
	} else if(!strncasecomp(buffer,"MAIL_ADRS:",10)) {
		StrAllocCopy(mail_adrs,buffer+10);
#endif /* VMS */

	} else if(!strncasecomp(buffer,"PRINTER:",8)) {
	        add_printer_to_list (&buffer[8],&printers);

	} else if(!strncasecomp(buffer,"DOWNLOADER:",11)) {
	        add_item_to_list(&buffer[11],&downloaders);

	} else if(!strncasecomp(buffer,"NNTPSERVER:",11)) {
	    if(getenv("NNTPSERVER") == NULL) {
#ifdef VMS
		strcpy(temp, "NNTPSERVER");
		Define_VMSLogical(temp, (char *)&buffer[11]);
#else
		strcpy(temp, "NNTPSERVER=");
		StrAllocCopy(NNTPSERVER_putenv_cmd, temp);
		StrAllocCat(NNTPSERVER_putenv_cmd, (char *)&buffer[11]);
		putenv(NNTPSERVER_putenv_cmd);
#endif /* VMS */
	    }

	} else if(!strncasecomp(buffer,"http_proxy:",11)) {
	    if(getenv("http_proxy") == NULL) {
#ifdef VMS
		strcpy(temp, "http_proxy");
		Define_VMSLogical(temp, (char *)&buffer[11]);
#else
		strcpy(temp, "http_proxy=");
		StrAllocCopy(http_proxy_putenv_cmd, temp);
		StrAllocCat(http_proxy_putenv_cmd, (char *)&buffer[11]);
		putenv(http_proxy_putenv_cmd);
#endif /* VMS */
	    }

	} else if(!strncasecomp(buffer,"https_proxy:",12)) {
	    if(getenv("https_proxy") == NULL) {
#ifdef VMS
		strcpy(temp, "https_proxy");
		Define_VMSLogical(temp, (char *)&buffer[12]);
#else
		strcpy(temp, "https_proxy=");
		StrAllocCopy(https_proxy_putenv_cmd, temp);
		StrAllocCat(https_proxy_putenv_cmd, (char *)&buffer[12]);
		putenv(https_proxy_putenv_cmd);
#endif /* VMS */
	    }

	} else if(!strncasecomp(buffer,"ftp_proxy:",10)) {
	    if(getenv("ftp_proxy") == NULL) {
#ifdef VMS
		strcpy(temp, "ftp_proxy");
		Define_VMSLogical(temp, (char *)&buffer[10]);
#else
		strcpy(temp, "ftp_proxy=");
		StrAllocCopy(ftp_proxy_putenv_cmd, temp);
		StrAllocCat(ftp_proxy_putenv_cmd, (char *)&buffer[10]);
		putenv(ftp_proxy_putenv_cmd);
#endif /* VMS */
	    }

	} else if(!strncasecomp(buffer,"gopher_proxy:",13)) {
	    if(getenv("gopher_proxy") == NULL) {
#ifdef VMS
		strcpy(temp, "gopher_proxy");
		Define_VMSLogical(temp, (char *)&buffer[13]);
#else
		strcpy(temp, "gopher_proxy=");
		StrAllocCopy(gopher_proxy_putenv_cmd, temp);
		StrAllocCat(gopher_proxy_putenv_cmd, (char *)&buffer[13]);
		putenv(gopher_proxy_putenv_cmd);
#endif /* VMS */
	    }

	} else if(!strncasecomp(buffer,"news_proxy:",11)) {
	    if(getenv("news_proxy") == NULL) {
#ifdef VMS
		strcpy(temp, "news_proxy");
		Define_VMSLogical(temp, (char *)&buffer[11]);
#else
		strcpy(temp, "news_proxy=");
		StrAllocCopy(news_proxy_putenv_cmd, temp);
		StrAllocCat(news_proxy_putenv_cmd, (char *)&buffer[11]);
		putenv(news_proxy_putenv_cmd);
#endif /* VMS */
	    }

	} else if(!strncasecomp(buffer,"snews_proxy:",12)) {
	    if(getenv("snews_proxy") == NULL) {
#ifdef VMS
		strcpy(temp, "snews_proxy");
		Define_VMSLogical(temp, (char *)&buffer[12]);
#else
		strcpy(temp, "snews_proxy=");
		StrAllocCopy(snews_proxy_putenv_cmd, temp);
		StrAllocCat(snews_proxy_putenv_cmd, (char *)&buffer[12]);
		putenv(snews_proxy_putenv_cmd);
#endif /* VMS */
	    }

	} else if(!strncasecomp(buffer,"nntp_proxy:",11)) {
	    if(getenv("nntp_proxy") == NULL) {
#ifdef VMS
		strcpy(temp, "nntp_proxy");
		Define_VMSLogical(temp, (char *)&buffer[11]);
#else
		strcpy(temp, "nntp_proxy=");
		StrAllocCopy(nntp_proxy_putenv_cmd, temp);
		StrAllocCat(nntp_proxy_putenv_cmd, (char *)&buffer[11]);
		putenv(nntp_proxy_putenv_cmd);
#endif /* VMS */
	    }

	} else if(!strncasecomp(buffer,"wais_proxy:",11)) {
	    if(getenv("wais_proxy") == NULL) {
#ifdef VMS
		strcpy(temp, "wais_proxy");
		Define_VMSLogical(temp, (char *)&buffer[11]);
#else
		strcpy(temp, "wais_proxy=");
		StrAllocCopy(wais_proxy_putenv_cmd, temp);
		StrAllocCat(wais_proxy_putenv_cmd, (char *)&buffer[11]);
		putenv(wais_proxy_putenv_cmd);
#endif /* VMS */
	    }

	} else if(!strncasecomp(buffer,"finger_proxy:",13)) {
	    if(getenv("finger_proxy") == NULL) {
#ifdef VMS
		strcpy(temp, "finger_proxy");
		Define_VMSLogical(temp, (char *)&buffer[13]);
#else
		strcpy(temp, "finger_proxy=");
		StrAllocCopy(finger_proxy_putenv_cmd, temp);
		StrAllocCat(finger_proxy_putenv_cmd, (char *)&buffer[13]);
		putenv(finger_proxy_putenv_cmd);
#endif /* VMS */
	    }

	} else if(!strncasecomp(buffer,"no_proxy:",9)) {
	    if(getenv("no_proxy") == NULL) {
#ifdef VMS
		strcpy(temp, "no_proxy");
		Define_VMSLogical(temp, (char *)&buffer[9]);
#else
		strcpy(temp, "no_proxy=");
		StrAllocCopy(no_proxy_putenv_cmd, temp);
		StrAllocCat(no_proxy_putenv_cmd, (char *)&buffer[9]);
		putenv(no_proxy_putenv_cmd);
#endif /* VMS */
	    }

#ifdef EXEC_LINKS
	} else if(!strncasecomp(buffer,"TRUSTED_EXEC:",13)) {
		add_trusted(&buffer[13], EXEC_PATH); /* Add exec path */
#endif /* EXEC_LINKS */

#ifdef LYNXCGI_LINKS
	} else if(!strncasecomp(buffer,"TRUSTED_LYNXCGI:",16)) {
		add_trusted(&buffer[16], CGI_PATH); /* Add CGI path */

	} else if(!strncasecomp(buffer,"LYNXCGI_ENVIRONMENT:",20)) {
		add_lynxcgi_environment(buffer+20);
#endif /* LYNXCGI_LINKS */

#ifdef DIRED_SUPPORT
	} else if(!strncasecomp(buffer,"UPLOADER:",9)) {
	        add_item_to_list(&buffer[9],&uploaders);

	} else if(!strncasecomp(buffer,"DIRED_MENU:",11)) {
	        add_menu_item(&buffer[11]);

#endif /* DIRED_SUPPORT */

	} else if(!strncasecomp(buffer,"LYNX_HOST_NAME:",15)) {
		StrAllocCopy(LYHostName,buffer+15);

	} else if(!strncasecomp(buffer,"SUBSTITUTE_UNDERSCORES:",23)) {
		use_underscore = is_true(buffer+23);

#ifdef AMIGA
	} else if(!strncasecomp(buffer,"TEMPDIR:",8)) {
		if (access(buffer+8,F_OK|W_OK|R_OK)==0) // Access allowed ?
			StrAllocCopy(lynx_temp_space,buffer+8);// Yes, use it.

	} else if(!strncasecomp(buffer,"DOWNLOADDIR:",12)) {
#ifdef ALYNX_GCC_COMPAT_H
		LYAddDownloadDir(buffer+12);
#else
		char *downdir = NULL;
		if ((buffer[12]=='$') && (buffer[13])) {
			downdir = getenv(buffer+13);
		}
		else {
		        downdir = buffer+12;
		}
		if ((downdir==NULL) || (access(downdir,F_OK|W_OK|R_OK)))
			downdir = getenv("HOME");
		
		StrAllocCopy(DOWNLOAD_DIR,downdir);
#endif

	} else if(!strncasecomp(buffer,"MAILCOMMAND:",12)) {
	        StrAllocCopy(system_mail,buffer+12); 
#endif
	} else if(!strncasecomp(buffer,"HISTORICAL_COMMENTS:",20)) {
		historical_comments = is_true(buffer+20);

	} else if(!strncasecomp(buffer,"SOFT_DQUOTES:",13)) {
		soft_dquotes = is_true(buffer+13);

	} else if(!strncasecomp(buffer,"ENABLE_SCROLLBACK:",18)) {
		enable_scrollback = is_true(buffer+18);

	} else if(!strncasecomp(buffer,"SCAN_FOR_BURIED_NEWS_REFS:",26)) {
		scan_for_buried_news_references = is_true(buffer+26);

	} else if(!strncasecomp(buffer,"LOCALHOST_ALIAS:",16)) {
	        LYAddLocalhostAlias(buffer+16);

	} else if(!strncasecomp(buffer,"INFOSECS:",9)) {
		strcpy(temp, buffer+9);
		for (i = 0; temp[i]; i++) {
		    if (!isdigit(temp[i])) {
		        temp[i] = '\0';
			break;
		    }
		}
		if (temp[0])
		    InfoSecs = atoi(temp);

	} else if(!strncasecomp(buffer,"MESSAGESECS:",12)) {
		strcpy(temp, buffer+12);
		for (i = 0; temp[i]; i++) {
		    if (!isdigit(temp[i])) {
		        temp[i] = '\0';
			break;
		    }
		}
		if (temp[0])
		    MessageSecs = atoi(temp);

	} else if(!strncasecomp(buffer,"ALERTSECS:",10)) {
		strcpy(temp, buffer+10);
		for (i = 0; temp[i]; i++) {
		    if (!isdigit(temp[i])) {
		        temp[i] = '\0';
			break;
		    }
		}
		if (temp[0])
		    AlertSecs = atoi(temp);

#ifndef VMS
	} else if(!strncasecomp(buffer,"LIST_FORMAT:",12)) {
		StrAllocCopy(list_format, buffer+12);
#endif /* !VMS */

	} else if(!strncasecomp(buffer,"ALWAYS_RESUBMIT_FORMS:",22)) {
	    LYresubmit_forms = is_true(buffer+22);

        }  /* end of Huge if */
    } /* end if while */
    fclose(fp);

    /*
     * If any DOWNLOADER: commands have always_enabled set (:TRUE),
     * make override_no_download TRUE, so that other restriction
     * settings will not block presentation of a download menu
     * with those always_enabled options still available. - FM
     */
    if (downloaders != NULL) {
    	int count;
	lynx_html_item_type *cur_download;

        for(count=0, cur_download=downloaders; cur_download != NULL; 
			    cur_download = cur_download->next, count++) {
	    if (cur_download->always_enabled) {
	        override_no_download = TRUE;
		break;
	    }
	}
    }
}
