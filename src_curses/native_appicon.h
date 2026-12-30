#ifndef ALYNX_NATIVE_APPICON_H
#define ALYNX_NATIVE_APPICON_H

void NativeAppIconOpen(void);
void NativeAppIconClose(void);
unsigned long NativeAppIconSignal(void);
int NativeAppIconPoll(void);
int NativeDropPending(void);
int NativeTakeDrop(char *path, int size);

#endif
