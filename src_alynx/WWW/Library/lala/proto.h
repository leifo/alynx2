#ifdef _PROTO_H
#define _PROTO_H
/* Prototypes for functions defined in
HTParse.c
 */

char * HTStrip(char * );

char * HTParse(const char * , const char * , int );

void HTSimplify(char * );

char * HTRelative(char * , char * );

char * HTEscape(const char * , unsigned char mask);

char * HTUnEscape(char * );

/* Prototypes for functions defined in
HTAccess.c
 */

extern char * HTClientHost;

extern FILE * logfile;

extern BOOLEAN HTSecure;

extern BOOLEAN using_proxy;

extern HTFormat HTOutputFormat;

extern HTStream * HTOutputStream;

BOOLEAN HTRegisterProtocol(HTProtocol * );

HTStream * HTSaveStream(HTParentAnchor * );

extern char * use_this_url_instead;

BOOLEAN HTLoadAbsolute(DocAddress const * );

BOOLEAN HTLoadRelative(char const * , HTParentAnchor * );

BOOLEAN HTLoadAnchor(HTAnchor * );

BOOLEAN HTSearch(char const * , HTParentAnchor * );

BOOLEAN HTSearchAbsolute(char const * , char const * );

/* Prototypes for functions defined in
HTTP.c
 */

int HTLoadHTTP(char * , HTParentAnchor * , HTFormat , HTStream * );

extern HTProtocol HTTP;

/* Prototypes for functions defined in
HTFile.c
 */

extern int HTDirAccess;

extern int HTDirReadme;

void HTSetSuffix(char const * , char const * , char const * , double );

char * HTCacheFileName(char const * );

char * HTLocalName(char const * );

char * WWW_nameOfFile(char const * );

char const * HTFileSuffix(HTAtom * );

HTFormat HTFileFormat(char const * , HTAtom ** );

double HTFileValue(char const * );

BOOLEAN HTEditable(char const * );

HTStream * HTFileSaveStream(HTParentAnchor * );

void HTDirEntry(HTStructured * , char const * , char const * );

void HTDirTitles(HTStructured * , HTAnchor * );

int HTLoadFile(char const * , HTParentAnchor * , HTFormat , HTStream * );

extern HTProtocol HTFTP;

extern HTProtocol HTFile;

/* Prototypes for functions defined in
HTBTree.c
 */

HTBTree * HTBTree_new(HTComparer );

void HTBTree_free(HTBTree * );

void HTBTreeAndObject_free(HTBTree * );

void HTBTree_add(HTBTree * , void * );

HTBTElement * HTBTree_next(HTBTree * , HTBTElement * );

/* Prototypes for functions defined in
HTFTP.c
 */

extern BOOLEAN HTfileSortMethod;

int compare_EntryInfo_structs(EntryInfo * , EntryInfo * );

int HTFTPLoad(char const * , HTParentAnchor * , HTFormat , HTStream * );

/* Prototypes for functions defined in
HTTCP.c
 */

int HTInetStatus(char * );

unsigned int HTCardinal(int * , char ** , unsigned int );

char const * HTInetString(SockA * );

int HTParseInet(SockA * , char const * );

char const * HTHostName(void);

int HTDoConnect(char * , char * , int , int * );

int HTDoRead(int , void * , unsigned int );

/* Prototypes for functions defined in
SGML.c
 */

HTTag * SGMLFindTag(SGML_dtd const * , char const * );

void SGML_free(HTStream * );

void SGML_abort(HTStream * , HTError );

void SGML_character(HTStream * , char );

void SGML_string(HTStream * , char const * );

void SGML_write(HTStream * , char const * , int );

extern HTStreamClass const SGMLParser;

HTStream * SGML_new(SGML_dtd const * , HTStructured *, HTParentAnchor * );

/* Prototypes for functions defined in
HTMLDTD.c
 */

extern SGML_dtd const HTML_dtd;

void HTStartAnchor(HTStructured * , char const * , char const * );

/* Prototypes for functions defined in
HTPlain.c
 */

extern HTStreamClass const HTPlain;

HTStream * HTPlainPresent(HTPresentation * , HTParentAnchor * , HTStream * );

/* Prototypes for functions defined in
HTWriter.c
 */

HTStream * HTWriter_new(int );

HTStream * HTASCIIWriter(int );

/* Prototypes for functions defined in
HTFWriter.c
 */

HTStream * HTBlackHole(void);

HTStream * HTFWriter_new(FILE * );

HTStream * HTSaveAndExecute(HTPresentation * , HTParentAnchor * , HTStream * );

HTStream * HTSaveLocally(HTPresentation * , HTParentAnchor * , HTStream * );

/* Prototypes for functions defined in
HTMLGen.c
 */

HTStructured * HTMLGenerator(HTStream * );

HTStream * HTPlainToHTML(HTPresentation * , HTParentAnchor * , HTStream * );

/* Prototypes for functions defined in
HTChunk.c
 */

HTChunk * HTChunkCreate(int );

void HTChunkClear(HTChunk * );

void HTChunkFree(HTChunk * );

void HTChunkPutc(HTChunk * , char );

void HTChunkEnsure(HTChunk * , int );

void HTChunkTerminate(HTChunk * );

void HTChunkPuts(HTChunk * , char const * );

/* Prototypes for functions defined in
HTAtom.c
 */

HTAtom * HTAtom_for(char const * );

HTList * HTAtom_templateMatches(char const * );

/* Prototypes for functions defined in
HTAnchor.c
 */

HTChildAnchor * HTAnchor_findChild(HTParentAnchor * , char const * );

HTChildAnchor * HTAnchor_findChildAndLink(HTParentAnchor * , char const * , char const * , HTLinkType * );

HTAnchor * HTAnchor_findAddress(DocAddress const * );

BOOLEAN HTAnchor_delete(HTParentAnchor * );

void HTAnchor_makeLastChild(HTChildAnchor * );

HTParentAnchor * HTAnchor_parent(HTAnchor * );

void HTAnchor_setDocument(HTParentAnchor * , HyperDoc * );

HyperDoc * HTAnchor_document(HTParentAnchor * );

char * HTAnchor_address(HTAnchor * );

void HTAnchor_setFormat(HTParentAnchor * , HTFormat );

HTFormat HTAnchor_format(HTParentAnchor * );

void HTAnchor_setIndex(HTParentAnchor * , char * );

BOOLEAN HTAnchor_isIndex(HTParentAnchor * );

BOOLEAN HTAnchor_hasChildren(HTParentAnchor * );

char const * HTAnchor_title(HTParentAnchor * );

void HTAnchor_setTitle(HTParentAnchor * , char const * );

void HTAnchor_appendTitle(HTParentAnchor * , char const * );

char const * HTAnchor_owner(HTParentAnchor * );

void HTAnchor_setOwner(HTParentAnchor * , char const * );

BOOLEAN HTAnchor_link(HTAnchor * , HTAnchor * , HTLinkType * );

HTAnchor * HTAnchor_followMainLink(HTAnchor * );

HTAnchor * HTAnchor_followTypedLink(HTAnchor * , HTLinkType * );

BOOLEAN HTAnchor_makeMainLink(HTAnchor * , HTLink * );

HTList * HTAnchor_methods(HTParentAnchor * );

void * HTAnchor_protocol(HTParentAnchor * );

void HTAnchor_setProtocol(HTParentAnchor * , void * );

char * HTAnchor_physical(HTParentAnchor * );

void HTAnchor_setPhysical(HTParentAnchor * , char * );

/* Prototypes for functions defined in
HTStyle.c
 */

HTStyle * HTStyleNew(void);

HTStyle * HTStyleNewNamed(char const * );

HTStyle * HTStyleFree(HTStyle * );

HTStyle * HTStyleNamed(HTStyleSheet * , char const * );

HTStyleSheet * HTStyleSheetAddStyle(HTStyleSheet * , HTStyle * );

HTStyleSheet * HTStyleSheetRemoveStyle(HTStyleSheet * , HTStyle * );

HTStyleSheet * HTStyleSheetNew(void);

HTStyleSheet * HTStyleSheetFree(HTStyleSheet * );

/* Prototypes for functions defined in
HTList.c
 */

HTList * HTList_new(void);

void HTList_delete(HTList * );

void HTList_addObject(HTList * , void * );

BOOLEAN HTList_removeObject(HTList * , void * );

void * HTList_removeLastObject(HTList * );

void * HTList_removeFirstObject(HTList * );

int HTList_count(HTList * );

int HTList_indexOf(HTList * , void * );

void * HTList_objectAt(HTList * , int );

/* Prototypes for functions defined in
HTString.c
 */

extern int WWW_TraceFlag;

extern char const * HTLibraryVersion;

int strcasecomp(char const * , char const * );

int strncasecomp(char const * , char const * , int );

char * HTSACopy(char ** , char const * );

char * HTSACat(char ** , char const * );

char * HTNextField(char ** );

/* Prototypes for functions defined in
HTAlert.c
 */

void HTAlert(char const * );

void HTProgress(char const * );

BOOLEAN HTConfirm(char const * );

char * HTPrompt(char const * , char const * );

char * HTPromptPassword(char const * );

void HTPromptUsernameAndPassword(char const * , char ** , char ** );

/* Prototypes for functions defined in
HTRules.c
 */

extern char * HTBinDir;

extern char * HTSearchScript;

int HTAddRule(HTRuleOp , char const * , char const * );

int HTClearRules(void);

char * HTTranslate(char const * );

int HTSetConfiguration(char const * );

int HTLoadRules(char const * );

/* Prototypes for functions defined in
HTFormat.c
 */

extern double HTMaxSecs;

extern double HTMaxLength;

extern int loading_length;

extern BOOLEAN HTOutputSource;

extern HTList * HTPresentations;

extern HTPresentation * default_presentation;

void HTSetPresentation(char const * , char const * , double , double , double );

void HTSetConversion(char const * , char const * , HTConverter * , double , double , double );

void HTInitInput(int );

extern int interrupted_in_htgetcharacter;

char HTGetCharacter(void);

int HTOutputBinary(int , FILE * );

HTStream * HTStreamStack(HTFormat , HTFormat , HTStream * , HTParentAnchor * );

double HTStackValue(HTFormat , HTFormat , double , long );

int HTCopy(int , HTStream * );

void HTFileCopy(FILE * , HTStream * );

void HTCopyNoCR(int , HTStream * );

int HTParseSocket(HTFormat , HTFormat , HTParentAnchor * , int , HTStream * );

int HTParseFile(HTFormat , HTFormat , HTParentAnchor * , FILE * , HTStream * );

HTStream * HTNetToText(HTStream * );

/* Prototypes for functions defined in
HTInit.c
 */

void HTFormatInit(void);

void HTFileInit(void);

/* Prototypes for functions defined in
HTMIME.c
 */

extern char * redirecting_url;

HTStream * HTMIMEConvert(HTPresentation * , HTParentAnchor * , HTStream * );

HTStream * HTNetMIME(HTPresentation * , HTParentAnchor * , HTStream * );

/* Prototypes for functions defined in
HTHistory.c
 */

void HTHistory_record(HTAnchor * );

HTAnchor * HTHistory_backtrack(void);

BOOLEAN HTHistory_canBacktrack(void);

HTAnchor * HTHistory_moveBy(int );

BOOLEAN HTHistory_canMoveBy(int );

HTAnchor * HTHistory_read(int );

HTAnchor * HTHistory_recall(int );

void HTHistory_leavingFrom(HTAnchor * );

/* Prototypes for functions defined in
HTNews.c
 */

extern char * HTNewsHost;

char const * HTGetNewsHost(void);

void HTSetNewsHost(char const * );

int HTLoadNews(char const * , HTParentAnchor * , HTFormat , HTStream * );

extern HTProtocol HTNews;

/* Prototypes for functions defined in
HTGopher.c
 */

extern BOOLEAN HT_Is_Gopher_URL;

int HTLoadGopher(char const * , HTParentAnchor * , HTFormat , HTStream * );

extern HTProtocol HTGopher;

/* Prototypes for functions defined in
HTTelnet.c
 */

extern HTProtocol HTTelnet;

extern HTProtocol HTRlogin;

extern HTProtocol HTTn3270;

/* Prototypes for functions defined in
HTAuth.c
 */

HTAAUser * HTAA_authenticate(HTAAScheme , char * , HTAAProt * );

/* Prototypes for functions defined in
HTAAUtil.c
 */

HTAAScheme HTAAScheme_enum(char const * );

char * HTAAScheme_name(HTAAScheme );

HTAAMethod HTAAMethod_enum(char const * );

char * HTAAMethod_name(HTAAMethod );

BOOLEAN HTAAMethod_inList(HTAAMethod , HTList * );

BOOLEAN HTAA_templateMatch(char const * , char const * );

BOOLEAN HTAA_templateCaseMatch(char const * , char const * );

char * HTAA_makeProtectionTemplate(char const * );

HTAssocList * HTAA_parseArgList(char * );

void HTAA_setupReader(char * , int , int );

char * HTAA_getUnfoldedLine(void);

/* Prototypes for functions defined in
HTAAServ.c
 */

extern time_t theTime;

char * HTAA_statusMessage(void);

int HTAA_checkAuthorization(char const * , char const * , char const * , char * );

char * HTAA_composeAuthHeaders(void);

void HTAA_startLogging(FILE * );

/* Prototypes for functions defined in
HTAABrow.c
 */

void HTAAForwardAuth_set(char const * , char const * );

void HTAAForwardAuth_reset(void);

char * HTAA_composeAuth(char const * , int const , char const * );

BOOLEAN HTAA_shouldRetryWithAuth(char * , int , int );

/* Prototypes for functions defined in
HTAAFile.c
 */

void HTAAFile_nextRec(FILE * );

int HTAAFile_readField(FILE * , char * , int );

int HTAAFile_readList(FILE * , HTList * , int );

/* Prototypes for functions defined in
HTAAProt.c
 */

int HTAA_getUid(void);

int HTAA_getGid(void);

void HTAA_setDefaultProtection(char const * , char const * , char const * );

void HTAA_setCurrentProtection(char const * , char const * , char const * );

HTAAProt * HTAA_getCurrentProtection(void);

HTAAProt * HTAA_getDefaultProtection(void);

void HTAA_clearProtections(void);

/* Prototypes for functions defined in
HTACL.c
 */

char * HTAA_getAclFilename(char const * );

FILE * HTAA_openAcl(char const * );

void HTAA_closeAcl(FILE * );

GroupDef * HTAA_getAclEntry(FILE * , char const * , HTAAMethod );

/* Prototypes for functions defined in
HTAssoc.c
 */

HTAssocList * HTAssocList_new(void);

void HTAssocList_delete(HTAssocList * );

void HTAssocList_add(HTAssocList * , char const * , char const * );

char * HTAssocList_lookup(HTAssocList * , char const * );

/* Prototypes for functions defined in
HTGroup.c
 */

GroupDef * HTAA_parseGroupDef(FILE * );

void HTAA_resolveGroupReferences(GroupDef * , GroupDefList * );

void HTAA_printGroupDef(GroupDef * );

GroupDefList * HTAA_readGroupFile(char const * );

HTAAFailReasonType HTAA_userAndInetInGroup(GroupDef * , char * , char * , char * );

void GroupDef_delete(GroupDef * );

/* Prototypes for functions defined in
HTLex.c
 */

extern char lex_buffer[40];

extern int lex_line;

void unlex(LexItem );

LexItem lex(FILE * );

char * lex_verbose(LexItem );

/* Prototypes for functions defined in
HTPasswd.c
 */

char * HTAA_encryptPasswd(char const * );

BOOLEAN HTAA_passwdMatch(char const * , char const * );

int HTAAFile_readPasswdRec(FILE * , char * , char * );

BOOLEAN HTAA_checkPassword(char const * , char const * , char const * );

/* Prototypes for functions defined in
HTUU.c
 */

int HTUU_encode(unsigned char * , unsigned int , char * );

int HTUU_decode(char * , unsigned char * , int );

/* Prototypes for functions defined in
HTWSRC.c
 */

extern char const * hex;

char from_hex(char );

void give_parameter(HTStream * , int );

extern HTStreamClass WSRCParserClass;

HTStream * HTWSRCConvert(HTPresentation * , HTParentAnchor * , HTStream * );

#endif
