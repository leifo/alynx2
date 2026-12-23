/*                                               The HTML DTD -- software interface in libwww
                              HTML DTD - SOFTWARE INTERFACE
                                             
   SGML purists should excuse the use of the term "DTD" in this file to represent
   DTD-related information which is not exactly a DTD itself.
   
   The C modular structure doesn't work very well here, as the dtd is partly in the .h and
   partly in the .c which are not very independent.  Tant pis.
   
 */
#ifndef HTMLDTD_H
#define HTMLDTD_H

#ifndef HTUTILS_H
#include "HTUtils.h"
#endif /* HTUTILS_H */
#include "SGML.h"

/*

Element Numbers

 */

/*

   Must Match all tables by element!
   These include tables in HTMLDTD.c and code in HTML.c.
   
 */
typedef enum _HTMLElement {
        HTML_A,
        HTML_ADDRESS,
	HTML_ALIAS,
	HTML_APPLET,
	HTML_AREA,
        HTML_B,
	HTML_BANNER,
	HTML_BASE,
	HTML_BGSOUND,
	HTML_BLINK,
	HTML_BLOCKQUOTE,
	HTML_BODY,
	HTML_BODYTEXT,
	HTML_BQ,
	HTML_BR,
        HTML_CAPTION,
	HTML_CENTER,
	HTML_CITE,
	HTML_CODE,
	HTML_COMMENT,
	HTML_CREDIT,
        HTML_DD,
	HTML_DFN,
	HTML_DIR,
	HTML_DIV,
        HTML_DL,
	HTML_DLC,
	HTML_DT,
        HTML_EM,
	HTML_EMBED,
	HTML_FIG,
	HTML_FN,
	HTML_FORM,
        HTML_H1,
	HTML_H2,
	HTML_H3,
	HTML_H4,
	HTML_H5,
	HTML_H6,
	HTML_HEAD,
	HTML_HR,
	HTML_HTML,
        HTML_I,
	HTML_IMG,
	HTML_INPUT,
	HTML_INSERT,
	HTML_ISINDEX,
        HTML_KBD,
        HTML_LEFT,
	HTML_LH,
	HTML_LI,
	HTML_LINK,
	HTML_LISTING,
        HTML_MAP,
	HTML_MARQUEE,
	HTML_MATH,
	HTML_MENU,
	HTML_META,
	HTML_MH,
	HTML_NEXTID,
	HTML_NOTE,
        HTML_OBJECT,
        HTML_OL,
	HTML_OPTION,
	HTML_OVERLAY,
	HTML_P,
	HTML_PARAM,
	HTML_PLAINTEXT,
	HTML_PRE,
	HTML_RIGHT,
        HTML_SAMP,
	HTML_SCRIPT,
	HTML_SELECT,
	HTML_SPOT,
	HTML_STRONG,
	HTML_STYLE,
	HTML_TAB,
	HTML_TABLE,
	HTML_TD,
	HTML_TEXTAREA,
	HTML_TH,
	HTML_TITLE,
	HTML_TR,
	HTML_TT,
        HTML_U,
	HTML_UL,
        HTML_VAR,
	HTML_XMP } HTMLElement;

#define HTML_ELEMENTS 88

/*

Attribute numbers

 */

/*

   Identifier is HTML_<element>_<attribute>.
   These must match the tables in HTML.c!
   
 */
#define HTML_MH_HIDDEN          0
#define HTML_MH_STYLE           1
#define HTML_MH_ATTRIBUTES      2

#define HTML_A_CLASS            0
#define HTML_A_CLEAR            1
#define HTML_A_COORDS           2
#define HTML_A_DIR              3
#define HTML_A_HREF             4
#define HTML_A_ID               5
#define HTML_A_ISMAP            6
#define HTML_A_LANG             7
#define HTML_A_MD               8
#define HTML_A_NAME             9 /* Use ID for HTML 3.0 - FM */
#define HTML_A_REL             10
#define HTML_A_REV             11
#define HTML_A_SHAPE           12
#define HTML_A_STYLE           13
#define HTML_A_TARGET          14
#define HTML_A_TITLE           15
#define HTML_A_TYPE            16
#define HTML_A_URN             17
#define HTML_A_ATTRIBUTES      18

#define HTML_ADDRESS_CLASS      0
#define HTML_ADDRESS_CLEAR      1
#define HTML_ADDRESS_DIR        2
#define HTML_ADDRESS_ID         3
#define HTML_ADDRESS_LANG       4
#define HTML_ADDRESS_NOWRAP     5
#define HTML_ADDRESS_STYLE      6
#define HTML_ADDRESS_ATTRIBUTES 7

#define HTML_ALIAS_CLASSID      0
#define HTML_ALIAS_CODE         1
#define HTML_ALIAS_DATA         2
#define HTML_ALIAS_ID           3
#define HTML_ALIAS_STYLE        4
#define HTML_ALIAS_TYPE         5
#define HTML_ALIAS_ATTRIBUTES   6

#define	HTML_APPLET_ALIGN       0
#define	HTML_APPLET_ALT         1
#define	HTML_APPLET_CLASS       2
#define	HTML_APPLET_CLEAR       3
#define	HTML_APPLET_CODE        4
#define	HTML_APPLET_CODEBASE    5
#define	HTML_APPLET_DIR         6
#define	HTML_APPLET_HEIGHT      7
#define	HTML_APPLET_HSPACE      8
#define	HTML_APPLET_ID          9
#define	HTML_APPLET_LANG       10
#define	HTML_APPLET_NAME       11
#define	HTML_APPLET_STYLE      12
#define	HTML_APPLET_VSPACE     13
#define	HTML_APPLET_WIDTH      14
#define	HTML_APPLET_ATTRIBUTES 15

#define	HTML_AREA_ALT           0
#define	HTML_AREA_CLASS         1
#define	HTML_AREA_CLEAR         2
#define	HTML_AREA_COORDS        3
#define	HTML_AREA_DIR           4
#define	HTML_AREA_HREF          5
#define	HTML_AREA_ID            6
#define	HTML_AREA_LANG          7
#define	HTML_AREA_NOHREF        8
#define	HTML_AREA_SHAPE         9
#define	HTML_AREA_STYLE        10
#define	HTML_AREA_ATTRIBUTES   11

#define HTML_BASE_HREF          0
#define HTML_BASE_ATTRIBUTES    1

#define HTML_BGSOUND_CLASS      0
#define HTML_BGSOUND_CLEAR      1
#define HTML_BGSOUND_DIR        2
#define HTML_BGSOUND_ID         3
#define HTML_BGSOUND_LANG       4
#define HTML_BGSOUND_LOOP       5
#define HTML_BGSOUND_SRC        6
#define HTML_BGSOUND_STYLE      7
#define HTML_BGSOUND_ATTRIBUTES 8

#define HTML_BQ_CLASS           0
#define HTML_BQ_CLEAR           1
#define HTML_BQ_DIR             2
#define HTML_BQ_ID              3
#define HTML_BQ_LANG            4
#define HTML_BQ_NOWRAP          5
#define HTML_BQ_STYLE           6
#define HTML_BQ_ATTRIBUTES      7

#define HTML_BODYTEXT_CLASS     0
#define HTML_BODYTEXT_CLEAR     1
#define HTML_BODYTEXT_DATA      2
#define HTML_BODYTEXT_DIR       3
#define HTML_BODYTEXT_ID        4
#define HTML_BODYTEXT_LANG      5
#define HTML_BODYTEXT_NAME      6
#define HTML_BODYTEXT_OBJECT    7
#define HTML_BODYTEXT_REF       8
#define HTML_BODYTEXT_STYLE    9
#define HTML_BODYTEXT_TYPE     10
#define HTML_BODYTEXT_VALUE    11
#define HTML_BODYTEXT_VALUETYPE  12
#define HTML_BODYTEXT_ATTRIBUTES 13

#define HTML_BODY_ALINK         0
#define HTML_BODY_BACKGROUND    1
#define HTML_BODY_BGCOLOR       2
#define HTML_BODY_CLASS         3
#define HTML_BODY_CLEAR         4
#define HTML_BODY_DIR           5
#define HTML_BODY_ID            6
#define HTML_BODY_LANG          7
#define HTML_BODY_LINK          8
#define HTML_BODY_STYLE         9
#define HTML_BODY_TEXT         10
#define HTML_BODY_VLINK        11
#define HTML_BODY_ATTRIBUTES   12

#define HTML_CAPTION_ALIGN      0
#define HTML_CAPTION_CLASS      1
#define HTML_CAPTION_CLEAR      2
#define HTML_CAPTION_DIR        3
#define HTML_CAPTION_ID         4
#define HTML_CAPTION_LANG       5
#define HTML_CAPTION_STYLE      6
#define HTML_CAPTION_ATTRIBUTES 7

#define HTML_CREDIT_CLASS       0
#define HTML_CREDIT_CLEAR       1
#define HTML_CREDIT_DIR         2
#define HTML_CREDIT_ID          3
#define HTML_CREDIT_LANG        4
#define HTML_CREDIT_STYLE       5
#define HTML_CREDIT_ATTRIBUTES  6

#define HTML_DIV_ALIGN          0
#define HTML_DIV_CLASS          1
#define HTML_DIV_CLEAR          2
#define HTML_DIV_DIR            3
#define HTML_DIV_ID             4
#define HTML_DIV_LANG           5
#define HTML_DIV_STYLE          6
#define HTML_DIV_ATTRIBUTES     7

#define HTML_DL_CLASS           0
#define HTML_DL_CLEAR           1
#define HTML_DL_COMPACT         2
#define HTML_DL_DIR             3
#define HTML_DL_ID              4
#define HTML_DL_LANG            5
#define HTML_DL_STYLE           6
#define HTML_DL_ATTRIBUTES      7

#define HTML_EMBED_ALIGN        0
#define HTML_EMBED_ALT          1
#define HTML_EMBED_BORDER       2
#define HTML_EMBED_CLASS        3
#define HTML_EMBED_CLEAR        4
#define HTML_EMBED_DIR          5
#define HTML_EMBED_HEIGHT       6
#define HTML_EMBED_ID           7
#define HTML_EMBED_IMAGEMAP     8
#define HTML_EMBED_ISMAP        9
#define HTML_EMBED_LANG        10
#define HTML_EMBED_MD          11
#define HTML_EMBED_NAME        12
#define HTML_EMBED_NOFLOW      13
#define HTML_EMBED_PARAMS      14
#define HTML_EMBED_SRC         15
#define HTML_EMBED_STYLE       16
#define HTML_EMBED_UNITS       17
#define HTML_EMBED_USEMAP      18
#define HTML_EMBED_WIDTH       19
#define HTML_EMBED_ATTRIBUTES  20

#define HTML_FIG_ALIGN          0
#define HTML_FIG_BORDER         1
#define HTML_FIG_CLASS          2
#define HTML_FIG_CLEAR          3
#define HTML_FIG_DIR            4
#define HTML_FIG_HEIGHT         5
#define HTML_FIG_ID             6
#define HTML_FIG_IMAGEMAP       7
#define HTML_FIG_LANG           8
#define HTML_FIG_MD             9
#define HTML_FIG_NOFLOW        10
#define HTML_FIG_SRC           11
#define HTML_FIG_STYLE         12
#define HTML_FIG_UNITS         13
#define HTML_FIG_WIDTH         14
#define HTML_FIG_ATTRIBUTES    15

#define HTML_FN_CLASS           0
#define HTML_FN_CLEAR           1
#define HTML_FN_DIR             2
#define HTML_FN_ID              3
#define HTML_FN_LANG            4
#define HTML_FN_STYLE           5
#define HTML_FN_ATTRIBUTES      6

#define HTML_FORM_ACTION        0
#define HTML_FORM_CLASS         1
#define HTML_FORM_CLEAR         2
#define HTML_FORM_DIR           3
#define HTML_FORM_ENCTYPE       4
#define HTML_FORM_ID            5
#define HTML_FORM_LANG          6
#define HTML_FORM_METHOD        7
#define HTML_FORM_SCRIPT        8
#define HTML_FORM_STYLE         9
#define HTML_FORM_TITLE        10
#define HTML_FORM_ATTRIBUTES   11

#define HTML_GEN_CLASS          0
#define HTML_GEN_CLEAR          1
#define HTML_GEN_DIR            2
#define HTML_GEN_ID             3
#define HTML_GEN_LANG           4
#define HTML_GEN_STYLE          5
#define HTML_GEN_ATTRIBUTES     6

#define HTML_H_ALIGN            0
#define HTML_H_CLASS            1
#define HTML_H_CLEAR            2
#define HTML_H_DINGBAT          3
#define HTML_H_DIR              4
#define HTML_H_ID               5
#define HTML_H_LANG             6
#define HTML_H_MD               7
#define HTML_H_NOWRAP           8
#define HTML_H_SEQNUM           9
#define HTML_H_SKIP            10
#define HTML_H_SRC             11
#define HTML_H_STYLE           12
#define HTML_H_ATTRIBUTES      13

#define HTML_HR_ALIGN           0	/* Netscape attribute - FM */
#define HTML_HR_CLASS           1
#define HTML_HR_CLEAR           2
#define HTML_HR_DIR             3
#define HTML_HR_ID              4
#define HTML_HR_MD              5
#define HTML_HR_SIZE            6	/* Netscape attribute - FM */
#define HTML_HR_SRC             7
#define HTML_HR_STYLE           8
#define HTML_HR_WIDTH           9	/* Netscape attribute - FM */
#define HTML_HR_ATTRIBUTES     10

#define HTML_IMG_ALIGN          0
#define HTML_IMG_ALT            1
#define HTML_IMG_BORDER         2
#define HTML_IMG_CLASS          3
#define HTML_IMG_CLEAR          4
#define HTML_IMG_DIR            5
#define HTML_IMG_HEIGHT         6
#define HTML_IMG_ID             7
#define HTML_IMG_ISMAP          8
#define HTML_IMG_LANG           9
#define HTML_IMG_MD            10
#define HTML_IMG_SRC           11
#define HTML_IMG_STYLE         12
#define HTML_IMG_UNITS         13
#define HTML_IMG_USEMAP        14
#define HTML_IMG_WIDTH         15
#define HTML_IMG_ATTRIBUTES    16

#define HTML_INPUT_ACCEPT       0
#define HTML_INPUT_ALIGN        1
#define HTML_INPUT_CHECKED      2
#define HTML_INPUT_CLASS        3
#define HTML_INPUT_CLEAR        4
#define HTML_INPUT_DIR          5
#define HTML_INPUT_DISABLED     6
#define HTML_INPUT_ERROR        7
#define HTML_INPUT_HEIGHT       8
#define HTML_INPUT_ID           9
#define HTML_INPUT_LANG        10
#define HTML_INPUT_MAX         11
#define HTML_INPUT_MAXLENGTH   12
#define HTML_INPUT_MD          13
#define HTML_INPUT_MIN         14
#define HTML_INPUT_NAME        15
#define HTML_INPUT_SIZE        16
#define HTML_INPUT_SRC         17
#define HTML_INPUT_STYLE       18
#define HTML_INPUT_TYPE        19
#define HTML_INPUT_VALUE       20
#define HTML_INPUT_WIDTH       21
#define HTML_INPUT_ATTRIBUTES  22

#define HTML_INSERT_ALIGN       0
#define HTML_INSERT_BORDER      1
#define HTML_INSERT_CLASS       2
#define HTML_INSERT_CLASSID     3
#define HTML_INSERT_CODE        4
#define HTML_INSERT_DATA        5
#define HTML_INSERT_DIR         6
#define HTML_INSERT_HEIGHT      7
#define HTML_INSERT_HSPACE      8
#define HTML_INSERT_ID          9
#define HTML_INSERT_ISMAP      10
#define HTML_INSERT_LANG       11
#define HTML_INSERT_STYLE      12
#define HTML_INSERT_TYPE       13
#define HTML_INSERT_USEMAP     14
#define HTML_INSERT_VSPACE     15
#define HTML_INSERT_WIDTH      16
#define HTML_INSERT_ATTRIBUTES 17

#define HTML_ISINDEX_ACTION     0  /* Treat as synonym for HREF. - FM */
#define HTML_ISINDEX_HREF       1  /* HTML 3.0 "action". - FM */
#define HTML_ISINDEX_PROMPT     2  /* HTML 3.0 "prompt". - FM */
#define HTML_ISINDEX_ATTRIBUTES 3

#define HTML_LINK_HREF          0
#define HTML_LINK_REL           1
#define HTML_LINK_REV           2
#define HTML_LINK_STYLE         3
#define HTML_LINK_TITLE         4  /* HTML 3.0 for REL. - FM */
#define HTML_LINK_ATTRIBUTES    5

#define HTML_LI_CLASS           0
#define HTML_LI_CLEAR           1
#define HTML_LI_DINGBAT         2
#define HTML_LI_DIR             3
#define HTML_LI_ID              4
#define HTML_LI_LANG            5
#define HTML_LI_MD              6
#define HTML_LI_SRC             8
#define HTML_LI_SKIP            7
#define HTML_LI_STYLE           9
#define HTML_LI_ATTRIBUTES     10

#define HTML_MAP_CLASS          0
#define HTML_MAP_CLEAR          1
#define HTML_MAP_DIR            2
#define HTML_MAP_ID             3
#define HTML_MAP_LANG           4
#define HTML_MAP_NAME           5
#define HTML_MAP_STYLE          6
#define HTML_MAP_TITLE          7
#define HTML_MAP_ATTRIBUTES     8

#define HTML_MATH_BOX           0
#define HTML_MATH_CLASS         1
#define HTML_MATH_CLEAR         2
#define HTML_MATH_DIR           3
#define HTML_MATH_ID            4
#define HTML_MATH_LANG          5
#define HTML_MATH_STYLE         6
#define HTML_MATH_ATTRIBUTES    7

#define HTML_META_CHARSET       0
#define HTML_META_CONTENT       1
#define HTML_META_HTTP_EQUIV    2  /* For parsing in HTML.c - FM */
#define HTML_META_NAME          3
#define HTML_META_ATTRIBUTES    4

#define NEXTID_N 		0

#define HTML_NOTE_CLASS         0
#define HTML_NOTE_CLEAR         1
#define HTML_NOTE_DIR           2
#define HTML_NOTE_ID            3
#define HTML_NOTE_LANG          4
#define HTML_NOTE_MD            5
#define HTML_NOTE_ROLE          6 /* Old name for CLASS - FM */
#define HTML_NOTE_SRC           7
#define HTML_NOTE_STYLE         8
#define HTML_NOTE_ATTRIBUTES    9

#define HTML_OBJECT_ALIGN       0
#define HTML_OBJECT_BORDER      1
#define HTML_OBJECT_CLASS       2
#define HTML_OBJECT_CLASSID     3
#define HTML_OBJECT_CODEBASE    4
#define HTML_OBJECT_CODETYPE    5
#define HTML_OBJECT_DATA        6
#define HTML_OBJECT_DECLARE     7
#define HTML_OBJECT_DIR         8
#define HTML_OBJECT_HEIGHT      9
#define HTML_OBJECT_HSPACE     10
#define HTML_OBJECT_ID         11
#define HTML_OBJECT_LANG       12
#define HTML_OBJECT_NAME       13
#define HTML_OBJECT_SHAPES     14
#define HTML_OBJECT_STANDBY    15
#define HTML_OBJECT_STYLE      16
#define HTML_OBJECT_TYPE       17
#define HTML_OBJECT_USEMAP     18
#define HTML_OBJECT_VSPACE     19
#define HTML_OBJECT_WIDTH      20
#define HTML_OBJECT_ATTRIBUTES 21

#define HTML_OL_CLASS           0
#define HTML_OL_CLEAR           1
#define HTML_OL_COMPACT         2
#define HTML_OL_CONTINUE        3
#define HTML_OL_DIR             4
#define HTML_OL_ID              5
#define HTML_OL_LANG            6
#define HTML_OL_SEQNUM          7
#define HTML_OL_START           8
#define HTML_OL_STYLE           9
#define HTML_OL_TYPE           10
#define HTML_OL_ATTRIBUTES     11

#define HTML_OPTION_CLASS       0
#define HTML_OPTION_CLEAR       1
#define HTML_OPTION_DIR         2
#define HTML_OPTION_DISABLED    3
#define HTML_OPTION_ERROR       4
#define HTML_OPTION_ID          5
#define HTML_OPTION_LANG        6
#define HTML_OPTION_SELECTED    7
#define HTML_OPTION_SHAPE       8
#define HTML_OPTION_STYLE       9
#define HTML_OPTION_VALUE      10
#define HTML_OPTION_ATTRIBUTES 11

#define HTML_OVERLAY_CLASS      0
#define HTML_OVERLAY_HEIGHT     1
#define HTML_OVERLAY_ID         2
#define HTML_OVERLAY_IMAGEMAP   3
#define HTML_OVERLAY_MD         4
#define HTML_OVERLAY_SRC        5
#define HTML_OVERLAY_STYLE      6
#define HTML_OVERLAY_UNITS      7
#define HTML_OVERLAY_WIDTH      8
#define HTML_OVERLAY_X          9
#define HTML_OVERLAY_Y         10
#define HTML_OVERLAY_ATTRIBUTES 11

#define HTML_P_ALIGN            0
#define HTML_P_CLASS            1
#define HTML_P_CLEAR            2
#define HTML_P_DIR              3
#define HTML_P_ID               4
#define HTML_P_LANG             5
#define HTML_P_STYLE            6
#define HTML_P_NOWRAP           7
#define HTML_P_ATTRIBUTES       8

#define HTML_PARAM_ACCEPT       0
#define HTML_PARAM_ACCEPT_CHARSET  1
#define HTML_PARAM_ACCEPT_ENCODING 2
#define HTML_PARAM_CLASS        3
#define HTML_PARAM_CLEAR        4
#define HTML_PARAM_DATA         5
#define HTML_PARAM_DIR          6
#define HTML_PARAM_ID           7
#define HTML_PARAM_LANG         8
#define HTML_PARAM_NAME         9
#define HTML_PARAM_OBJECT      10
#define HTML_PARAM_REF         11
#define HTML_PARAM_STYLE       12
#define HTML_PARAM_TYPE        13
#define HTML_PARAM_VALUE       14
#define HTML_PARAM_VALUEREF    15  /* Use VALUETYPE (DATA|REF|OBJECT). - FM */
#define HTML_PARAM_VALUETYPE   16
#define HTML_PARAM_ATTRIBUTES  17

#define HTML_SCRIPT_CLASS       0
#define HTML_SCRIPT_CLEAR       1
#define HTML_SCRIPT_DIR         2
#define HTML_SCRIPT_EVENT       3
#define HTML_SCRIPT_FOR         4
#define HTML_SCRIPT_ID          5
#define HTML_SCRIPT_LANG        6
#define HTML_SCRIPT_LANGUAGE    7
#define HTML_SCRIPT_NAME        8
#define HTML_SCRIPT_SCRIPTENGINE 9
#define HTML_SCRIPT_SRC        10
#define HTML_SCRIPT_STYLE      11
#define HTML_SCRIPT_TYPE       12
#define HTML_SCRIPT_ATTRIBUTES 13

#define HTML_SELECT_ALIGN       0
#define HTML_SELECT_CLASS       1
#define HTML_SELECT_CLEAR       2
#define HTML_SELECT_DIR         3
#define HTML_SELECT_DISABLED    4
#define HTML_SELECT_ERROR       5
#define HTML_SELECT_HEIGHT      6
#define HTML_SELECT_ID          7
#define HTML_SELECT_LANG        8
#define HTML_SELECT_MD          9
#define HTML_SELECT_MULTIPLE   10
#define HTML_SELECT_NAME       11
#define HTML_SELECT_SIZE       12
#define HTML_SELECT_STYLE      13
#define HTML_SELECT_UNITS      14
#define HTML_SELECT_WIDTH      15
#define HTML_SELECT_ATTRIBUTES 16

#define HTML_STYLE_NOTATION     0
#define HTML_STYLE_ATTRIBUTES   1

#define HTML_TAB_ALIGN          0
#define HTML_TAB_CLASS          1
#define HTML_TAB_CLEAR          2
#define HTML_TAB_DIR            3
#define HTML_TAB_DP             4
#define HTML_TAB_ID             5
#define HTML_TAB_INDENT         6
#define HTML_TAB_LANG           7
#define HTML_TAB_STYLE          8
#define HTML_TAB_TO             9
#define HTML_TAB_ATTRIBUTES    10

#define HTML_TABLE_ALIGN        0
#define HTML_TABLE_BORDER       1
#define HTML_TABLE_CLASS        2
#define HTML_TABLE_CLEAR        3
#define HTML_TABLE_COLSPEC      4
#define HTML_TABLE_DIR          5
#define HTML_TABLE_DP           6
#define HTML_TABLE_ID           7
#define HTML_TABLE_LANG         8
#define HTML_TABLE_NOFLOW       9
#define HTML_TABLE_NOWRAP      10
#define HTML_TABLE_STYLE       11
#define HTML_TABLE_UNITS       12
#define HTML_TABLE_WIDTH       13
#define HTML_TABLE_ATTRIBUTES  14

#define HTML_TD_ALIGN           0
#define HTML_TD_AXES            1
#define HTML_TD_AXIS            2
#define HTML_TD_CLASS           3
#define HTML_TD_CLEAR           4
#define HTML_TD_COLSPAN         5
#define HTML_TD_DIR             6
#define HTML_TD_DP              7
#define HTML_TD_ID              8
#define HTML_TD_LANG            9
#define HTML_TD_NOWRAP         10
#define HTML_TD_ROWSPAN        11
#define HTML_TD_STYLE          12
#define HTML_TD_VALIGN         13
#define HTML_TD_ATTRIBUTES     14

#define HTML_TEXTAREA_ALIGN     0
#define HTML_TEXTAREA_CLASS     1
#define HTML_TEXTAREA_CLEAR     2
#define HTML_TEXTAREA_COLS      3
#define HTML_TEXTAREA_DIR       4
#define HTML_TEXTAREA_DISABLED  5
#define HTML_TEXTAREA_ERROR     6
#define HTML_TEXTAREA_ID        7
#define HTML_TEXTAREA_LANG      8
#define HTML_TEXTAREA_NAME      9
#define HTML_TEXTAREA_ROWS     10
#define HTML_TEXTAREA_STYLE    11
#define HTML_TEXTAREA_ATTRIBUTES 12

#define HTML_TR_ALIGN           0
#define HTML_TR_CLASS           1
#define HTML_TR_CLEAR           2
#define HTML_TR_DIR             3
#define HTML_TR_DP              4
#define HTML_TR_ID              5
#define HTML_TR_LANG            6
#define HTML_TR_NOWRAP          7
#define HTML_TR_STYLE           8
#define HTML_TR_VALIGN          9
#define HTML_TR_ATTRIBUTES     10

#define HTML_UL_CLASS           0
#define HTML_UL_CLEAR           1
#define HTML_UL_COMPACT         2
#define HTML_UL_DINGBAT         3
#define HTML_UL_DIR             4
#define HTML_UL_ID              5
#define HTML_UL_LANG            6
#define HTML_UL_MD              7
#define HTML_UL_PLAIN           8
#define HTML_UL_SRC             9
#define HTML_UL_STYLE          10
#define HTML_UL_WRAP           11
#define HTML_UL_ATTRIBUTES     12

extern CONST SGML_dtd HTML_dtd;

/*

Start anchor element

   It is kinda convenient to have a particular routine for starting an anchor
   element, as everything else for HTML is simple anyway.
   
  ON ENTRY
  
   targetstream points to a structured stream object.
   
   name and href point to attribute strings or are NULL if the attribute is
   to be omitted.
   
 */
extern void HTStartAnchor PARAMS((
                HTStructured * targetstream,
                CONST char *    name,
                CONST char *    href));

/*

Start IsIndex element - FM

   It is kinda convenient to have a particular routine for starting an IsIndex
   element with the prompt and/or href (action) attributes specified.
   
  ON ENTRY
  
   targetstream points to a structured stream object.
   
   prompt and href point to attribute strings or are NULL if the attribute is
   to be omitted.
   
 */
extern void HTStartIsIndex PARAMS((
                HTStructured * targetstream,
                CONST char *    prompt,
                CONST char *    href));


#endif /* HTMLDTD_H */

/*

   End of module definition  */
