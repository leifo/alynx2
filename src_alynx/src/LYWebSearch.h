#ifndef ALYNX_WEB_SEARCH_H
#define ALYNX_WEB_SEARCH_H

/* The Intuition submenu has room for 29 engines, a separator and help. */
#define LY_WEB_SEARCH_MAX 29
#define LY_WEB_SEARCH_NAME_SIZE 32
#define LY_WEB_SEARCH_QUERY_SIZE 256

int LYWebSearchAdd(const char *definition);
int LYWebSearchCount(void);
int LYWebSearchCurrent(void);
const char *LYWebSearchName(int index);
void LYWebSearchSelect(int index);
void LYWebSearchSelectName(const char *name);
/* On success the caller owns the URL and the optional POST body. */
int LYWebSearchRequest(const char *query, char **url, char **post_data);

#endif
