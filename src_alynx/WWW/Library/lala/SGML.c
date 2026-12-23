/*			General SGML Parser code		SGML.c
**			========================
**
**	This module implements an HTStream object. To parse an
**	SGML file, create this object which is a parser. The object
**	is (currently) created by being passed a DTD structure,
**	and a target HTStructured oject at which to throw the parsed stuff.
**	
**	 6 Feb 93  Binary seraches used. Intreface modified.
*/
#include "HTUtils.h"
#include "tcp.h"		/* For FROMASCII */

#include "SGML.h"

#include <ctype.h>
/*#include <stdio.h> included in HTUtils.h -- FM */
#include "HTChunk.h"

#include "LYLeaks.h"

#define INVALID (-1)

/*	The State (context) of the parser
**
**	This is passed with each call to make the parser reentrant
**
*/

#define MAX_ATTRIBUTES 24	/* Max number of attributes per element */

	
/*		Element Stack
**		-------------
**	This allows us to return down the stack reselcting styles.
**	As we return, attribute values will be garbage in general.
*/
typedef struct _HTElement HTElement;
struct _HTElement {
	HTElement *	next;	/* Previously nested element or 0 */
	HTTag*		tag;	/* The tag at this level  */
};


/*	Internal Context Data Structure
**	-------------------------------
*/
struct _HTStream {

    CONST HTStreamClass *	isa;		/* inherited from HTStream */
    
    CONST SGML_dtd 		*dtd;
    HTStructuredClass	*actions;	/* target class  */
    HTStructured	*target;	/* target object */

    HTTag 		*current_tag;
    int 		current_attribute_number;
    HTChunk		*string;
    HTElement		*element_stack;
    HTParentAnchor      *anchor;
    const char          *skip_tag;
    unsigned            skip_match;
    int                 bom_probe;
    unsigned            utf_remaining;
    unsigned long       utf_value, utf_min;

    enum sgml_state { S_text, S_litteral, S_tag, S_tag_gap,
		S_attr, S_attr_gap, S_equals, S_value,
		S_ero, S_cro, S_exclamation, S_comment, S_doctype,
		S_squoted, S_dquoted, S_end, S_entity, S_junk_tag} state;
#ifdef CALLERDATA		  
    void *		callerData;
#endif
    BOOLEAN present[MAX_ATTRIBUTES];	/* Flags: attribute is present? */
    char * value[MAX_ATTRIBUTES];	/* malloc'd strings or NULL if none */
} ;


#define PUTC(ch) ((*context->actions->put_character)(context->target, ch))

extern BOOLEAN historical_comments;
extern BOOLEAN soft_dquotes;


/*	Handle Attribute
**	----------------
*/
/* PUBLIC CONST char * SGML_default = "";   ?? */

#ifdef __STDC__
PRIVATE void handle_attribute_name(HTStream * context, const char * s)
#else
PRIVATE void handle_attribute_name(context, s)
    HTStream * context;
    char *s;
#endif
{

    HTTag * tag = context->current_tag;
    attr* attributes = tag->attributes;

    int high, low, i, diff;		/* Binary search for attribute name */
    for(low=0, high=tag->number_of_attributes;
    		high > low ;
		diff < 0 ? (low = i+1) : (high = i) )  {
	i = (low + (high-low)/2);
	diff = strcasecomp(attributes[i].name, s);
	if (diff==0) {			/* success: found it */
    	    context->current_attribute_number = i;
	    context->present[i] = YES;
	    if (context->value[i]) {
		free(context->value[i]);
		context->value[i] = NULL;
	    }
	    return;
	} /* if */
	
    } /* for */
    
    if (TRACE)
	fprintf(stderr, "SGML: Unknown attribute %s for tag %s\n",
	    s, context->current_tag->name);
    context->current_attribute_number = INVALID;	/* Invalid */
}


/*	Handle attribute value
**	----------------------
*/
#ifdef __STDC__
PRIVATE void handle_attribute_value(HTStream * context, const char * s)
#else
PRIVATE void handle_attribute_value(context, s)
    HTStream * context;
    char *s;
#endif
{
    if (context->current_attribute_number != INVALID) {
	StrAllocCopy(context->value[context->current_attribute_number], s);
    } else {
        if (TRACE)
	    fprintf(stderr, "SGML: Attribute value %s ignored\n", s);
    }
    context->current_attribute_number = INVALID; /* can't have two assignments! */
}


/*	Handle entity
**	-------------
**
** On entry,
**	s	contains the entity name zero terminated
** Bugs:
**	If the entity name is unknown, the terminator is treated as
**	a printable non-special character in all cases, even if it is '<'
** Bug-fix:
**	Modified SGML_character() so we only come here with terminator
**	as '\0' and check a FoundEntity flag. -- Foteos Macrides
*/

PRIVATE BOOLEAN FoundEntity = FALSE;

#ifdef __STDC__
PRIVATE void handle_entity(HTStream * context, char term)
#else
PRIVATE void handle_entity(context, term)
    HTStream * context;
    char term;
#endif
{

    CONST char ** entities = context->dtd->entity_names;
    CONST char *s = context->string->data;
    int high, low, i, diff;

    FoundEntity = FALSE;
    for(low=0, high = context->dtd->number_of_entities;
    		high > low ;
		diff < 0 ? (low = i+1) : (high = i))   {  /* Binary serach */
	i = (low + (high-low)/2);
	diff = strcmp(entities[i], s);	/* Case sensitive! */
	if (diff==0) {			/* success: found it */
	    (*context->actions->put_entity)(context->target, i);
	    FoundEntity = TRUE;
	    return;
	}
    }
    /* If entity string not found, display as text */
    if (TRACE)
	fprintf(stderr, "SGML: Unknown entity %s\n", s); 
    PUTC('&');
    {
	CONST char *p;
	for (p=s; *p; p++) {
	    PUTC(*p);
	}
    }
    if (term != '\0')
        PUTC(term);
}


/*	End element
**	-----------
*/
#ifdef __STDC__
PRIVATE void end_element(HTStream * context, HTTag * old_tag)
#else
PRIVATE void end_element(context, old_tag)
    HTTag * old_tag;
    HTStream * context;
#endif
{
    if (TRACE)
        fprintf(stderr, "SGML: End   </%s>\n", old_tag->name);
    if (old_tag->contents == SGML_SKIP)
        return;
    if (old_tag->contents == SGML_EMPTY) {
        if (TRACE)
	    fprintf(stderr, "SGML: Illegal end tag </%s> found.\n",
	    		    old_tag->name);
	return;
    }
#ifdef WIND_DOWN_STACK
    while (context->element_stack) { /* Loop is error path only */
#else
    if (context->element_stack) { /* Substitute and remove one stack element */ 
#endif /* WIND_DOWN_STACK */
	HTElement * N = context->element_stack;
	HTTag * t = N->tag;
	
	if (old_tag != t) {		/* Mismatch: syntax error */
	    if (context->element_stack->next) {	/* This is not the last level */
		if (TRACE) fprintf(stderr,
	    	"SGML: Found </%s> when expecting </%s>. </%s> assumed.\n",
		    old_tag->name, t->name, t->name);
	    } else {			/* last level */
		if (TRACE) fprintf(stderr,
	            "SGML: Found </%s> when expecting </%s>. </%s> Ignored.\n",
		    old_tag->name, t->name, old_tag->name);
	        return;			/* Ignore */
	    }
	}
	
	context->element_stack = N->next;		/* Remove from stack */
	free(N);
	(*context->actions->end_element)(context->target,
		 t - context->dtd->tags);
#ifdef WIND_DOWN_STACK
	if (old_tag == t)
	    return;  /* Correct sequence */
#else
	return;
#endif /* WIND_DOWN_STACK */
	
	/* Syntax error path only */
	
    }
    if (TRACE)
        fprintf(stderr, "SGML: Extra end tag </%s> found and ignored.\n",
			old_tag->name);
}


/*	Start a element
*/
#ifdef __STDC__
PRIVATE void start_element(HTStream * context)
#else
PRIVATE void start_element(context)
    HTStream * context;
#endif
{
    HTTag * new_tag = context->current_tag;
    
    if (TRACE)
        fprintf(stderr, "SGML: Start <%s>\n", new_tag->name);
    if (new_tag->contents == SGML_SKIP) {
        context->skip_tag = new_tag->name;
        context->skip_match = 0;
        return;
    }
    (*context->actions->start_element)(
    	context->target,
	new_tag - context->dtd->tags,
	context->present,
	(CONST char**) context->value);  /* coerce type for think c */
    if (new_tag->contents != SGML_EMPTY) {		/* i.e. tag not empty */
	HTElement * N = (HTElement *)malloc(sizeof(HTElement));
        if (N == NULL)
	    outofmem(__FILE__, "start_element");
	N->next = context->element_stack;
	N->tag = new_tag;
	context->element_stack = N;
    }
}


/*		Find Tag in DTD tag list
**		------------------------
**
** On entry,
**	dtd	points to dtd structire including valid tag list
**	string	points to name of tag in question
**
** On exit,
**	returns:
**		NULL		tag not found
**		else		address of tag structure in dtd
*/
PUBLIC HTTag * SGMLFindTag ARGS2(CONST SGML_dtd*, dtd, CONST char *, string)
{
    int high, low, i, diff;
    for(low=0, high=dtd->number_of_tags;
    		high > low ;
		diff < 0 ? (low = i+1) : (high = i))   {  /* Binary serach */
	i = (low + (high-low)/2);
	diff = strcasecomp(dtd->tags[i].name, string);	/* Case insensitive */
	if (diff==0) {			/* success: found it */
	    return &dtd->tags[i];
	}
    }
    return NULL;
}

/*________________________________________________________________________
**			Public Methods
*/


/*	Could check that we are back to bottom of stack! @@  */

static void sgml_free_context(HTStream *context)
{
    int i;

    while (context->element_stack) {
        HTElement *element = context->element_stack;
        context->element_stack = element->next;
        free(element);
    }
    HTChunkFree(context->string);
    for (i = 0; i < MAX_ATTRIBUTES; ++i)
        free(context->value[i]);
    free(context);
}

PUBLIC void SGML_free ARGS1(HTStream *, context)
{
    (*context->actions->_free)(context->target);
    sgml_free_context(context);
}

PUBLIC void SGML_abort ARGS2(HTStream *, context, HTError, e)
{
    (*context->actions->_abort)(context->target, e);
    sgml_free_context(context);
}

/*	Read and write user callback handle
**	-----------------------------------
**
**   The callbacks from the SGML parser have an SGML context parameter.
**   These calls allow the caller to associate his own context with a
**   particular SGML context.
*/

#ifdef CALLERDATA		  
PUBLIC void* SGML_callerData ARGS1(HTStream *, context)
{
    return context->callerData;
}

PUBLIC void SGML_setCallerData ARGS2(HTStream *, context, void*, data)
{
    context->callerData = data;
}
#endif

PRIVATE void sgml_character ARGS2(HTStream *, context, char,c)

{
    CONST SGML_dtd *dtd	=	context->dtd;
    HTChunk	*string = 	context->string;
    static BOOLEAN lead_exclamation = FALSE;
    static BOOLEAN first_dash = FALSE;
    static BOOLEAN end_comment = FALSE;
    static BOOLEAN doctype_bracket = FALSE;
    CONST char * EntityName;
    extern int current_char_set;
    extern char *LYchar_set_names[];
    extern CONST char * HTMLGetEntityName PARAMS((int i));
    extern BOOLEAN HTUseRawLatin;

top:
    if (((unsigned char)c < 32) && (c != 9 && c != 10 && c != 13))
        return;	/* Ignore invalid ISO 646 7-bit control characters. */
    if ((unsigned char)c > 126 && (unsigned char)c < 160 &&
	((unsigned char)c == 127 ||
	 strncmp(LYchar_set_names[current_char_set],
		 "KOI8-R character set", 20))) {
        /* UTF-8 bytes within attributes still belong to the original URL
         * or form value. Decode only character data presented to the user. */
        if (!context->anchor || !context->anchor->charset ||
            strcmp(context->anchor->charset, "utf-8") ||
            (context->state != S_value && context->state != S_squoted &&
             context->state != S_dquoted))

            return;	/* Ignore ISO 8859 8-bit control characters. */
    }
    switch(context->state) {
    case S_text:
	if (c=='&' && (!context->element_stack || (
	    		 context->element_stack->tag  &&
	    		 ( context->element_stack->tag->contents == SGML_MIXED
			   || context->element_stack->tag->contents ==
			      				 SGML_RCDATA)
			))) {
	    /*	Setting up for entity, without the leading '&'
	     */
	    string->size = 0;
	    context->state = S_ero;
	    
	} else if (c=='<') {
	    string->size = 0;
	    context->state = (context->element_stack &&
	    		context->element_stack->tag  &&
	    		context->element_stack->tag->contents == SGML_LITTERAL) ?
	    			S_litteral : S_tag;
	} else if ((unsigned char)c == 160) {
            PUTC(1);	/* Convert nbsp to Lynx special character. */
	} else if ((unsigned char)c > 160 && !HTUseRawLatin &&
		   strncmp(LYchar_set_names[current_char_set],
		   	   "ISO Latin 1", 11)) {
	    int i;
	    int value;

	    string->size = 0;
	    value = (int)((unsigned char)c - 160);
	    EntityName = HTMLGetEntityName(value);
	    for (i = 0; EntityName[i]; i++)
	        HTChunkPutc(string, EntityName[i]);
	    HTChunkTerminate(string);
	    handle_entity(context, '\0');
	    if (!FoundEntity)
	        PUTC(';');
	} else {
	    PUTC(c);
	}
	break;

/*	In litteral mode, waits only for specific end tag!
**	Only for compatibility with old servers.
*/
    case S_litteral :
	HTChunkPutc(string, c);
	if ( TOUPPER(c) != ((string->size ==1) ? '/'
		: context->element_stack->tag->name[string->size-2])) {
	    int i;
	    
	    /*	If complete match, end litteral */
	    if ((c=='>') &&
	        (!context->element_stack->tag->name[string->size-2])) {
		end_element(context, context->element_stack->tag);
		string->size = 0;
		context->current_attribute_number = INVALID;
		context->state = S_text;
		break;
	    }		/* If Mismatch: recover string. */
	    PUTC( '<');
	    for (i=0; i<string->size; i++)	/* recover */
	       PUTC(
	       				      string->data[i]);
	    context->state = S_text;	
	}
	
        break;

/*	Character reference or Entity
*/
   case S_ero:
   	if (c=='#') {
	    context->state = S_cro;  /*   &# is Char Ref Open */ 
	    break;
	}
	context->state = S_entity;    /* Fall through! */
	
/*	Handle Entities
*/
    case S_entity:
	if (isalnum(c)) {
	    HTChunkPutc(string, c);
	} else {
	    HTChunkTerminate(string);
	    handle_entity(context, '\0');
	    context->state = S_text;
	    if (!FoundEntity && c != '<' && c != '&' &&
	    			c != '>' && c != '"')
	        PUTC(c);
	    if (c == '<' || c == '&' || c == '>' && c == '"')
	        goto top;
	}
	break;

/*	Character reference
*/
    case S_cro:
	if (isalnum(c))
	    HTChunkPutc(string, c);	/* accumulate a character NUMBER */
	else {
	    CONST char *p;
	    int value;
	    HTChunkTerminate(string);
	    if (sscanf(string->data, "%d", &value) == 1) {
	        if (value > 255 ||
		    (value < 32 &&
		     value != 9 && value != 10 && value != 13) ||
		    (value > 126 && value < 160 &&
		     (value == 127 ||
		      strncmp(LYchar_set_names[current_char_set],
		      "KOI8-R character set", 20)))) {	/* Illegal value. */
		    PUTC('&');
		    PUTC('#');
		    for (p=string->data; *p; p++) {
		        PUTC(*p);
		    }
		    context->state = S_text;
		    goto top;
		} else if (value == 160) {
		    PUTC(1);   /* Convert nbsp to Lynx special character. */
		} else if (value < 160 ||
			   HTUseRawLatin) {	 /* No conversion needed. */
	            PUTC(FROMASCII((char)value));
		} else {	    /* Convert and handle as named entity */
		    int i;
		    string->size = 0;
		    value -= 160;
		    EntityName = HTMLGetEntityName(value);
		    for (i = 0; EntityName[i]; i++)
		        HTChunkPutc(string, EntityName[i]);
		    HTChunkTerminate(string);
		    handle_entity(context, '\0');
		    if (!FoundEntity && c != '<' && c != '&')
		        PUTC(c);
		}
		context->state = S_text;
		if (c == '<' || c == '&' || c == '>' && c == '"')
		    goto top;
	    } else {
	        PUTC('&');
	        PUTC('#');
		for (p=string->data; *p; p++) {
		    PUTC(*p);
		}
		context->state = S_text;
		goto top;
	    }
	}
	break;

/*		Tag
*/	    
    case S_tag:					/* new tag */
	if (isalnum(c))
	    HTChunkPutc(string, c);
        else if (c == '!' && !string->size) {	/* <! */
	    context->state = S_exclamation;
	    lead_exclamation = TRUE;
	    doctype_bracket = FALSE;
	    HTChunkPutc(string, c);
	    break;
	} else {				/* End of tag name */
	    HTTag * t;
	    if (c=='/') {
		if (TRACE)
		    if (string->size!=0)
		        fprintf(stderr,"SGML: `<%s/' found!\n", string->data);
		context->state = S_end;
		break;
	    }
	    HTChunkTerminate(string) ;

	    t = SGMLFindTag(dtd, string->data);
	    if (!t) {
		if(TRACE)
		    fprintf(stderr, "SGML: *** Unknown element %s\n",
		    		    string->data);
		context->state = (c=='>') ? S_text : S_junk_tag;
		break;
	    }
	    context->current_tag = t;
	    
	    /*  Clear out attributes
	    */
	    
	    {
	        int i;
	        for (i=0; i< context->current_tag->number_of_attributes; i++)
	    	    context->present[i] = NO;
	    }
	    string->size = 0;
	    context->current_attribute_number = INVALID;
	    
	    if (c=='>') {
		if (context->current_tag->name)
		    start_element(context);
		context->state = S_text;
	    } else {
	        context->state = S_tag_gap;
	    }
	}
	break;

    case S_exclamation:
        if (lead_exclamation && c == '-') {
	    lead_exclamation = FALSE;
	    first_dash = TRUE;
	    HTChunkPutc(string, c);
	    break;
	}
	if (first_dash && c == '-') {
	    lead_exclamation = FALSE;
	    first_dash = FALSE;
	    end_comment = FALSE;
	    HTChunkPutc(string, c);
	    context->state = S_comment;
	    break;
	}
	lead_exclamation = FALSE;
	first_dash = FALSE;
	if (WHITE(c) && string->size == 8 &&
	    !strncasecomp(string->data, "!DOCTYPE", 8)) {
	    HTChunkPutc(string, c);
	    doctype_bracket = FALSE;
	    context->state = S_doctype;
	    break;
	}
	if (c == '>') {
	    HTChunkTerminate(string);
	    if(TRACE)
	        fprintf(stderr, "SGML: Identifier <%s>\n", string->data);
	    /* Could call function here, someday. - FM */
	    string->size = 0;
	    context->state = S_text;
	    break;
	}
	HTChunkPutc(string, c);
	break;

    case S_comment:
        if (historical_comments) { /* Any '>' terminates. */
	    if (c == '>') {
	        HTChunkTerminate(string);
		if(TRACE)
		    fprintf(stderr, "SGML: Comment <%s>\n", string->data);
		string->size = 0;
		end_comment = FALSE;
		first_dash = FALSE;
		context->state = S_text;
		break;
	    }
	    HTChunkPutc(string, c);
	    break;
	}
        if (!first_dash && c == '-') {
	    HTChunkPutc(string, c);
	    first_dash = TRUE;
	    break;
	}
	if (first_dash && c == '-') {
	    HTChunkPutc(string, c);
	    first_dash = FALSE;
	    if (!end_comment)
	        end_comment = TRUE;
	    else
	        end_comment = FALSE;
	    break;
	}
	if (end_comment && c == '>') {
	    HTChunkTerminate(string);
	    if(TRACE)
	        fprintf(stderr, "SGML: Comment <%s>\n", string->data);
	    /* Could call function here, someday. - FM */
	    string->size = 0;
	    end_comment = FALSE;
	    first_dash = FALSE;
	    context->state = S_text;
	    break;
	}
	first_dash = FALSE;
	if (end_comment && !isspace(c))
	    end_comment = FALSE;
	HTChunkPutc(string, c);
	break;

    case S_doctype:
        if (doctype_bracket) {
	    HTChunkPutc(string, c);
	    if (c == ']')
	        doctype_bracket = FALSE;
	    break;
	}
	if (c == '[' && WHITE(string->data[string->size - 1])) {
	    HTChunkPutc(string, c);
	    doctype_bracket = TRUE;
	    break;
	}
	if (c == '>') {
	    HTChunkTerminate(string);
	    if(TRACE)
	        fprintf(stderr, "SGML: Identifier <%s>\n", string->data);
	    /* Could call function here, someday. - FM */
	    string->size = 0;
	    context->state = S_text;
	    break;
	}
	HTChunkPutc(string, c);
	break;

    case S_tag_gap:		/* Expecting attribute or > */
	if (WHITE(c))
	    break;		/* Gap between attributes */
	if (c=='>') {		/* End of tag */
	    if (context->current_tag->name)
	    	start_element(context);
	    context->state = S_text;
	    break;
	}
	HTChunkPutc(string, c);
	context->state = S_attr;		/* Get attribute */
	break;
	
   				/* accumulating value */
    case S_attr:
	if (WHITE(c) || (c=='>') || (c=='=')) {		/* End of word */
	    HTChunkTerminate(string);
	    handle_attribute_name(context, string->data);
	    string->size = 0;
	    if (c=='>') {		/* End of tag */
		if (context->current_tag->name)
		    start_element(context);
		context->state = S_text;
		break;
	    }
	    context->state = (c=='=' ?  S_equals: S_attr_gap);
	} else {
	    HTChunkPutc(string, c);
	}
	break;
		
    case S_attr_gap:		/* Expecting attribute or = or > */
	if (WHITE(c))
	    break;		/* Gap after attribute */
	if (c=='>') {		/* End of tag */
	    if (context->current_tag->name)
	        start_element(context);
	    context->state = S_text;
	    break;
	} else if (c=='=') {
	    context->state = S_equals;
	    break;
	}
	HTChunkPutc(string, c);
	context->state = S_attr;		/* Get next attribute */
	break;
	
    case S_equals:		/* After attr = */ 
	if (WHITE(c))
	    break;		/* Before attribute value */
	if (c=='>') {		/* End of tag */
	    if (TRACE)
	        fprintf(stderr, "SGML: found = but no value\n");
	    if (context->current_tag->name)
	        start_element(context);
	    context->state = S_text;
	    break;
	    
	} else if (c=='\'') {
	    context->state = S_squoted;
	    break;

	} else if (c=='"') {
	    context->state = S_dquoted;
	    break;
	}
	HTChunkPutc(string, c);
	context->state = S_value;
	break;
	
    case S_value:
	if (WHITE(c) || (c=='>')) {		/* End of word */
	    HTChunkTerminate(string) ;
	    handle_attribute_value(context, string->data);
	    string->size = 0;
	    if (c=='>') {		/* End of tag */
		if (context->current_tag->name)
		    start_element(context);
		context->state = S_text;
		break;
	    }
	    else context->state = S_tag_gap;
	} else {
	    HTChunkPutc(string, c);
	}
	break;
		
    case S_squoted:		/* Quoted attribute value */
	if (c=='\'') {		/* End of attribute value */
	    HTChunkTerminate(string) ;
	    handle_attribute_value(context, string->data);
	    string->size = 0;
	    context->state = S_tag_gap;
	} else {
	    HTChunkPutc(string, c);
	}
	break;
	
    case S_dquoted:		/* Quoted attribute value */
	if (c=='"' ||		/* Valid end of attribute value */
	    (soft_dquotes &&	/*  If emulating old Netscape bug, treat '>' */
	     c=='>')) {		/*  as a co-terminator of dquoted and tag    */
	    HTChunkTerminate(string) ;
	    handle_attribute_value(context, string->data);
	    string->size = 0;
	    context->state = S_tag_gap;
	    if (c=='>')		/* We emulated the Netscape bug, so we go  */
	        goto top;	/* back and treat it as the tag terminator */
	} else {
	    HTChunkPutc(string, c);
	}
	break;
	
    case S_end:					/* </ */
	if (isalnum(c))
	    HTChunkPutc(string, c);
	else {				/* End of end tag name */
	    HTTag * t=0;
	    HTChunkTerminate(string) ;
	    if (!*string->data)	{	/* Empty end tag */
		if(context->element_stack)
	            t = context->element_stack->tag;
	    } else {
		t = SGMLFindTag(dtd, string->data);
	    }
	    if (!t) {
		if(TRACE)
		    fprintf(stderr, "Unknown end tag </%s>\n", string->data); 
	    } else {
	        context->current_tag = t;
		end_element( context, context->current_tag);
	    }

	    string->size = 0;
	    context->current_attribute_number = INVALID;
	    if (c!='>') {
		if (TRACE && !WHITE(c))
		    fprintf(stderr,"SGML: `</%s%c' found!\n", string->data, c);
		context->state = S_junk_tag;
	    } else {
	        context->state = S_text;
	    }
	}
	break;

		
    case S_junk_tag:
	if (c=='>') {
	    context->state = S_text;
	}
	
    } /* switch on context->state */

}  /* SGML_character */


/* Raw script text does not participate in tag, entity or comment parsing. */
static void sgml_skip_character(HTStream *context, unsigned char c)
{
    const char *tag = context->skip_tag;
    unsigned match = context->skip_match;
    unsigned full = 2 + strlen(tag);

    if (match == full + 1) {
        if (c == '>')
            context->skip_tag = NULL;
        return;
    }
    if (match == full) {
        if (c == '>')
            context->skip_tag = NULL;
        else if (WHITE(c) || c == '/')
            context->skip_match++;
        else
            context->skip_match = c == '<';
    } else if ((match == 0 && c == '<') ||
               (match == 1 && c == '/') ||
               (match >= 2 && TOUPPER(c) == tag[match - 2])) {
        context->skip_match++;
    } else {
        context->skip_match = c == '<';
    }
}

static void sgml_display_unicode(HTStream *context, unsigned long value)
{
    if (value >= 0xa0 && value <= 0xff) {
        sgml_character(context, (char)value);
        return;
    }
    switch (value) {
    case 0x2013: case 0x2014: PUTC('-'); break;
    case 0x2018: case 0x2019: case 0x201a: PUTC('\''); break;
    case 0x201c: case 0x201d: case 0x201e: PUTC('"'); break;
    case 0x2026: PUTC('.'); PUTC('.'); PUTC('.'); break;
    case 0x20ac: PUTC('E'); PUTC('U'); PUTC('R'); break;
    case 0x200b: case 0xfeff: break;
    default: PUTC('?'); break;
    }
}

PUBLIC void SGML_character ARGS2(HTStream *, context, char, c)
{
    unsigned char byte = (unsigned char)c;

    if (context->skip_tag) {
        sgml_skip_character(context, byte);
        return;
    }
    if (context->bom_probe >= 0) {
        static const unsigned char bom[] = {0xef, 0xbb, 0xbf};
        int seen = context->bom_probe;

        if (byte == bom[seen]) {
            if (++context->bom_probe == sizeof(bom)) {
                if (context->anchor)
                    StrAllocCopy(context->anchor->charset, "utf-8");
                context->bom_probe = -1;
            }
            return;
        }
        context->bom_probe = -1;
        if (seen) {
            int i;
            for (i = 0; i < seen; ++i)
                SGML_character(context, (char)bom[i]);
        }
    }

    if (context->state != S_text ||
        (!context->utf_remaining && byte < 0x80) ||
        !context->anchor || !context->anchor->charset ||
        strcmp(context->anchor->charset, "utf-8")) {
        sgml_character(context, c);
        return;
    }

    if (context->utf_remaining) {
        if ((byte & 0xc0) == 0x80) {
            context->utf_value = (context->utf_value << 6) | (byte & 0x3f);
            if (--context->utf_remaining == 0) {
                unsigned long value = context->utf_value;
                if (value < context->utf_min || value > 0x10ffff ||
                    (value >= 0xd800 && value <= 0xdfff))
                    PUTC('?');
                else
                    sgml_display_unicode(context, value);
            }
            return;
        }
        context->utf_remaining = 0;
        PUTC('?');
        if (byte < 0x80) {
            sgml_character(context, c);
            return;
        }
    }

    if (byte >= 0xc2 && byte <= 0xdf) {
        context->utf_remaining = 1;
        context->utf_value = byte & 0x1f;
        context->utf_min = 0x80;
    } else if (byte >= 0xe0 && byte <= 0xef) {
        context->utf_remaining = 2;
        context->utf_value = byte & 0x0f;
        context->utf_min = 0x800;
    } else if (byte >= 0xf0 && byte <= 0xf4) {
        context->utf_remaining = 3;
        context->utf_value = byte & 0x07;
        context->utf_min = 0x10000;
    } else {
        PUTC('?');
    }
}

PUBLIC void SGML_string ARGS2(HTStream *, context, CONST char*, str)
{
    CONST char *p;
    for(p=str; *p; p++)
        SGML_character(context, *p);
}


PUBLIC void SGML_write ARGS3(HTStream *, context, CONST char*, str, int, l)
{
    CONST char *p;
    CONST char *e = str+l;
    for(p=str; p<e; p++)
        SGML_character(context, *p);
}

/*_______________________________________________________________________
*/

/*	Structured Object Class
**	-----------------------
*/
PUBLIC CONST HTStreamClass SGMLParser = 
{		
	"SGMLParser",
	SGML_free,
	SGML_abort,
	SGML_character, 
	SGML_string,
	SGML_write,
}; 

/*	Create SGML Engine
**	------------------
**
** On entry,
**	dtd		represents the DTD, along with
**	actions		is the sink for the data as a set of routines.
**
*/

PUBLIC HTStream* SGML_new  ARGS3(
	CONST SGML_dtd *,	dtd,
	HTStructured *,		target,
        HTParentAnchor *,        anchor)
{
    int i;
    HTStream* context = (HTStream *) malloc(sizeof(*context));
    if (!context)
        outofmem(__FILE__, "SGML_begin");

    context->isa = &SGMLParser;
    context->string = HTChunkCreate(128);	/* Grow by this much */
    context->dtd = dtd;
    context->target = target;
    context->actions = (HTStructuredClass*)(((HTStream*)target)->isa);
    					/* Ugh: no OO */
    context->state = S_text;
    context->element_stack = 0;			/* empty */
    context->anchor = anchor;
    context->skip_tag = NULL;
    context->bom_probe = 0;
    context->utf_remaining = 0;

#ifdef CALLERDATA		  
    context->callerData = (void*) callerData;
#endif    
    for(i=0; i<MAX_ATTRIBUTES; i++) context->value[i] = 0;

    return context;
}

