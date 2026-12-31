#ifndef CFG_DEFS_H
#define CFG_DEFS_H 1

static const struct {
	const char *name;
	const char *value;
} config_cache[] = {
	{ "compiler", "SAS/C" },
};

static const struct {
	const char *name;
	const char *value;
} config_defines[] = {
	{ "ALYNX_293", "1" },
};

#endif /* CFG_DEFS_H */
