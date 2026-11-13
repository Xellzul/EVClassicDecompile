/* pending.h -- functions whose source file has not joined the shared headers yet. Notes: Research/notes/classic-headers.md */
#ifndef PENDING_H
#define PENDING_H

#include <Memory.h>
#include "evglobals.h"

typedef long QCErr;

pascal QCErr QCInstalled(void);
pascal Boolean QCIsActive(void);
pascal QCErr QCActivate(THz zone);
pascal QCErr QCDeactivate(void);

#endif
