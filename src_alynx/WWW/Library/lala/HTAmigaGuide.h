#ifndef ALYNX_HTAMIGAGUIDE_H
#define ALYNX_HTAMIGAGUIDE_H

#include "HTFormat.h"

int HTTryAmigaGuide(const char *address, const char *path,
                   HTParentAnchor *anchor, HTFormat format, HTStream *sink,
                   int *status);

int HTTryAmigaGuideContent(FILE *file, const char *filename,
                          HTParentAnchor *anchor, HTFormat format, HTStream *sink);

#endif
