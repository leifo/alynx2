
#ifndef LYOPTIONS_H
#define LYOPTIONS_H

extern void options NOPARAMS;

/* values for options */
#define L_EDITOR    2
#define L_DISPLAY   3
#define L_HOME      4
#define L_FTPSTYPE  5
#define L_MAIL_ADDRESS  6
#define L_SSEARCH   7
#define L_CHARSET   8
#define L_VIKEYS    9
#define L_EMACSKEYS 10
#define L_KEYPAD    11 
#define L_LINEED    13
#define L_LANGUAGE  14
#define L_PREF_CHARSET 15

#ifdef DIRED_SUPPORT
#define L_DIRED     16
#define L_SHOW_DOTFILES 17
#define L_USER_MODE 18
#define L_EXEC      19
#else
#define L_SHOW_DOTFILES 16
#define L_USER_MODE 17
#define L_EXEC      18
#endif

#endif /* LYOPTIONS_H */
