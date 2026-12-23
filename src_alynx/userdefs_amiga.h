#ifndef USERDEFS_AMIGA_H
#define USERDEFS_AMIGA_H 1

/*************************************************************************/
/*                       USERDEFS_AMIGA Section 1b                       */
/*************************************************************************/
#define NO_CUSERID
#define NO_UTMP
#define LONG_LIST
#define vfork forkl_OOPS
#define NO_SIZECHANGE
#define NO_CPU_LIMIT
#define LONG_LIST
#define NO_TTYTYPE
#define NO_CUSERID
#if !defined(AMIGA_AS225) && !defined(SIGHUP)
#define SIGHUP SIGINT
#endif

#ifdef __GNUC__
#define LYNX_CFG_FILE "PROGDIR:lynx.cfg"
#else
#define LYNX_CFG_FILE "AmiTCP:db/lynx.cfg"
#define LYNX_CFG_FILE2 "INET:db/lynx.cfg"
#define LYNX_CFG_FILE3 "PROGDIR:lynx.cfg"
#endif

#define GLOBAL_EXTENSION_MAP "ENV:Mosaic/mime.types"
#define PERSONAL_EXTENSION_MAP "mime.types"

#define GLOBAL_MAILCAP "ENV:Mosaic/mailcap"
#define PERSONAL_MAILCAP "mailcap"

#define SYSTEM_MAIL "mail"

#define LOCAL_DOMAIN ".de" /* not used until UTMP is defined! */

#define TELNET_COMMAND "telnet"

#define TN3270_COMMAND "tn3270"

#define RLOGIN_COMMAND "rlogin"

#define XLOADIMAGE_COMMAND "echo \"XLOADIMAGE_COMMAND not set. %s not shown.\""

#define INEWS "echo \"NO inews.\""

/*#define SYSTEM_MAIL "sendmail " */	/* WWW_FIX now GLOBAL settable */

#define TEMP_SPACE "T:" 		/* WWW_FIX this will be configurable */
					/* is fixed in 1.32 */

#define LIST_FORMAT "    %p %4l %-8.8o %-8.8g %7s %-12.12d %a"

/*************************************************************************/
/*                       USERDEFS_AMIGA Section 1c                       */
/*************************************************************************/

#define STARTFILE "file://localhost/alynx.html"

#define HELPFILE "file://localhost/PROGDIR:lynx_help/alynx_help.html"
/* #define HELPFILE "file://localhost/PATH_TO/lynx_help/lynx_help_main.html" */

#define DEFAULT_INDEX_FILE "http://www.w3.org/default.html"

#define GOTOBUFFER	  TRUE

/* #define JUMPFILE "/Lynx_Dir/jumps.html" */

#define NO_JUMPFILE "No jump file is currently available."
#define JUMP_PROMPT "Jump to (use '?' for list): "

#define JUMPBUFFER	  TRUE

#define PERMIT_GOTO_FROM_JUMP

/* #define LYNX_HOST_NAME "www.cc.ukans.edu" */

#define DEFAULT_CACHE_SIZE 10

#define ALWAYS_RESUBMIT_FORMS FALSE

#define PREFERRED_LANGUAGE "en"

#define PREFERRED_CHARSET ""


/*************************************************************************/
/*                       USERDEFS_AMIGA Section 2                        */
/*************************************************************************/

#define INFOSECS 1
#define MESSAGESECS 2
#define ALERTSECS 3

#define ANONYMOUS_USER "" 

#define SHOW_CURSOR FALSE

#define BOXVERT '*'
/* #define BOXVERT 0 */
#define BOXHORI '*'
/* #define BOXHORI 0 */

#define LY_UMLAUT

#define CAN_ANONYMOUS_INSIDE_DOMAIN_TELNET	TRUE

#define CAN_ANONYMOUS_OUTSIDE_DOMAIN_TELNET	TRUE

#define CAN_ANONYMOUS_INSIDE_DOMAIN_READ_NEWS	TRUE

#define CAN_ANONYMOUS_OUTSIDE_DOMAIN_READ_NEWS	FALSE

#define CAN_ANONYMOUS_INSIDE_DOMAIN_FTP		TRUE

#define CAN_ANONYMOUS_OUTSIDE_DOMAIN_FTP	TRUE

#define CAN_ANONYMOUS_INSIDE_DOMAIN_RLOGIN	TRUE

#define CAN_ANONYMOUS_OUTSIDE_DOMAIN_RLOGIN	TRUE

#define CAN_ANONYMOUS_GOTO		TRUE

#define CAN_ANONYMOUS_GOTO_TELNET_PORT	FALSE

#define CAN_ANONYMOUS_JUMP	TRUE

#define CAN_ANONYMOUS_MAIL	TRUE

#define CAN_ANONYMOUS_PRINT	FALSE

/* #define EXEC_LINKS  */ 
/* #define EXEC_SCRIPTS  */ 

/* #define LYNXCGI_LINKS */

#if defined(EXEC_LINKS) || defined(EXEC_SCRIPTS)

/* #define ALLOW_USERS_TO_CHANGE_EXEC_WITHIN_OPTIONS */

/* #define NEVER_ALLOW_REMOTE_EXEC */

#define LOCAL_EXECUTION_LINKS_ALWAYS_ON          FALSE
#define LOCAL_EXECUTION_LINKS_ON_BUT_NOT_REMOTE  FALSE
#define LOCAL_EXECUTION_LINKS_ALWAYS_OFF_FOR_ANONYMOUS FALSE

#endif /*  defined(EXEC_LINKS) || defined(EXEC_SCRIPTS) */

#define MAIL_SYSTEM_ERROR_LOGGING   FALSE  /*mail a message for every error?*/

#define CHECKMAIL	FALSE	/* report unread and new mail messages */

#define VI_KEYS_ALWAYS_ON           FALSE /* familiar h,j,k, & l */

#define EMACS_KEYS_ALWAYS_ON           FALSE /* familiar ^N, ^P, ^F, ^B */

#define DEFAULT_KEYPAD_MODE	       NUMBERS_AS_ARROWS

#define CASE_SENSITIVE_ALWAYS_ON    FALSE /* case sensitive user search */

#define NO_DOT_FILES    TRUE  /* disallow access to dot files */

#define MAKE_LINKS_FOR_ALL_IMAGES	FALSE /* inlines cast to links */

#define MAKE_PSEUDO_ALTS_FOR_INLINES	TRUE /* Use "[INLINE]" pseudo-ALTs */

#define SUBSTITUTE_UNDERSCORES	TRUE /* Use _underline_ format in dumps */

#define QUIT_DEFAULT_YES

#define TRAVERSE_FILE "traverse.dat"
#define TRAVERSE_FOUND_FILE "traverse2.dat"
#define TRAVERSE_REJECT_FILE "reject.dat"
#define TRAVERSE_ERRORS "traverse.errors"

/*************************************************************************/
/*                       USERDEFS_AMIGA Section 3                        */
/*************************************************************************/

#define LYNX_NAME "ALynx"

#ifndef HTTELNET_H
#include "version.h"
#endif

#define LYNX_VERSION VERSIONREVISION

#ifndef MAXINT
#define MAXINT 2147483647
#endif /* !MAXINT */

#ifdef QUIT_DEFAULT_YES
#define QUIT "Are you sure you want to quit? [Y] "
#else
#define QUIT "Are you sure you want to quit? [N] "
#endif /* QUIT_DEFAULT_YES */
#define HELP \
 "Commands: Use arrow keys to move, '?' for help, 'q' to quit, '<-' to go back."
#define MOREHELP \
 "-- press space for more, use arrow keys to move, '?' for help, 'q' to quit."
#define MORE "-- press space for next page --"
#define FORM_LINK_TEXT_MESSAGE \
 "(Text entry field) Enter text.  Use UP or DOWN arrows or tab to move off."
#define FORM_LINK_TEXT_UNM_MSG \
 "UNMODIFIABLE form text field.  Use UP or DOWN arrows or tab to move off."
#define FORM_LINK_TEXT_SUBMIT_MESSAGE \
 "(Form field) Enter text.  Use <return> to submit, arrows or tab to move off."
#define FORM_LINK_TEXT_SUBMIT_UNM_MSG \
 "UNMODIFIABLE form field.  Use UP or DOWN arrows or tab to move off."
#define FORM_LINK_TEXT_SUBMIT_MAILTO_MSG \
 "(mailto form field) Enter text.  Use <return> to submit, arrows to move off."
#define FORM_LINK_TEXT_SUBMIT_MAILTO_DIS_MSG \
 "(mailto form field) Mail is disallowed so you cannot submit."
#define FORM_LINK_PASSWORD_MESSAGE \
 "(Password entry field) Enter text.  Use UP or DOWN arrows or tab to move off."
#define FORM_LINK_PASSWORD_UNM_MSG \
 "UNMODIFIABLE form password.  Use UP or DOWN arrows or tab to move off."
#define FORM_LINK_CHECKBOX_MESSAGE \
 "(Checkbox Field)   Use right-arrow or <return> to toggle."
#define FORM_LINK_CHECKBOX_UNM_MSG \
 "UNMODIFIABLE form checkbox.  Use UP or DOWN arrows or tab to move off."
#define FORM_LINK_SUBMIT_MESSAGE \
 "(Form submit button) Use right-arrow or <return> to submit ('x' for no cache)."
#define FORM_LINK_RESUBMIT_MESSAGE \
 "(Form submit button) Use right-arrow or <return> to submit."
#define FORM_LINK_SUBMIT_DIS_MSG \
 "DISABLED form submit button.  Use UP or DOWN arrows or tab to move off."
#define FORM_LINK_SUBMIT_MAILTO_MSG \
 "(mailto form submit button) Use right-arrow or <return> to submit."
#define FORM_LINK_SUBMIT_MAILTO_DIS_MSG \
 "(mailto form submit button) Mail is disallowed so you cannot submit."
#define FORM_LINK_RESET_MESSAGE \
 "(Form reset button)   Use right-arrow or <return> to reset form to defaults."
#define FORM_LINK_RESET_DIS_MSG \
 "DISABLED form reset button.  Use UP or DOWN arrows or tab to move off."
#define FORM_LINK_OPTION_LIST_MESSAGE \
 "(Option list) Hit return and use arrow keys and return to select option."
#define FORM_LINK_OPTION_LIST_UNM_MSG \
 "UNMODIFIABLE option list.  Use return or arrow keys to review or leave."
#define NORMAL_LINK_MESSAGE \
 "(NORMAL LINK)   Use right-arrow or <return> to activate."
#define LINK_NOT_FOUND "The resource requested is not available at this time."
#define WWW_WAIT_MESSAGE "Getting %s"
#define ADVANCED_URL_MESSAGE "URL: %s"
#define WWW_FAIL_MESSAGE "Unable to access WWW file!!!"
#define WWW_INDEX_MESSAGE "This is a searchable index.  Use %s to search."
#define WWW_INDEX_MORE_MESSAGE \
 "--More--  This is a searchable index.  Use %s to search."
#define BAD_LINK_NUM_ENTERED "You have entered an invalid link number."
#define SOURCE_HELP \
 "Currently viewing document source.  Press '\\' to return to rendered version."
#define NOVICE_LINE_ONE \
 "  Arrow keys: Up and Down to move. Right to follow a link; Left to go back.  \n"
#define NOVICE_LINE_TWO \
 " H)elp O)ptions P)rint G)o M)ain screen Q)uit /=search [delete]=history list \n"
#define NOVICE_LINE_TWO_A \
 "  O)ther cmds  H)elp  K)eymap  G)oto  P)rint  M)ain screen  o)ptions  Q)uit  \n"
#define NOVICE_LINE_TWO_B \
 "  O)ther cmds  B)ack  E)dit  D)ownload ^R)eload ^W)ipe screen  search doc: / \n"
#define NOVICE_LINE_TWO_C \
 "  O)ther cmds  C)omment  History: <delete>  Bookmarks: V)iew, A)dd, R)emove  \n"
#define FORM_NOVICELINE_ONE \
 "            Enter text into the field by typing on the keyboard              "
#define FORM_NOVICELINE_TWO \
"    Ctrl-U to delete all text in field, [Backspace] to delete a character    "
#define RETURN_TO_LYNX "Press <return> to return to ALynx."

#ifdef DIRED_SUPPORT
#define DIRED_NOVICELINE \
 "  C)reate  D)ownload  E)dit  F)ull menu  M)odify  R)emove  T)ag  U)pload     \n"
#endif /* DIRED_SUPPORT */

#define MAXBASE 100       /* max length of base directory */
#define MAXHIGHLIGHT 160 /* max length of highlighted text */
#define MAXTARGET 130    /* max length of target string */
#define LINESIZE 1024    /* max length of line to read from file*/
#define MAXFNAME 1280	/* max filename length DDD/FILENAME.EXT */
#define MAXCOMMAND MAXFNAME /* max length of command should be the same */
#define MAXHIST  512	/* number of links we remember in history */
#define MAXLINKS 256	/* max links on one screen */

/* Check these paths on Unix. */
#define	COMPRESS_PATH	"/usr/ucb/compress"
#define	UNCOMPRESS_PATH	"/usr/ucb/uncompress"
#define UUDECODE_PATH   "/bin/uudecode"
#define	ZCAT_PATH	"/usr/local/bin/zcat"
#define	GZIP_PATH	"/usr/local/bin/gzip"
#define	ZIP_PATH	"/usr/local/bin/zip"
#define	UNZIP_PATH	"/usr/local/bin/unzip"
#define	INSTALL_PATH	"/bin/install"
#define	MKDIR_PATH	"/bin/mkdir"
#define	MV_PATH		"/bin/mv"
#define	RM_PATH		"/bin/rm"
#define	TAR_PATH	"/bin/tar"
#define	TOUCH_PATH	"/bin/touch"
#define COPY_PATH	"copy quiet" // LYDownload.c
#define CHMOD_PATH	"/bin/chmod"


#endif /* USERDEFS_AMIGA_H 1 */
