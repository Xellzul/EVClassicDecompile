/* Onyx Technology's QC API */
#ifndef QCAPI_H
#define QCAPI_H

#include <Memory.h>

typedef long QCErr;

pascal QCErr QCInstalled(void);
pascal Boolean QCIsActive(void);
pascal QCErr QCActivate(THz zone);
pascal QCErr QCDeactivate(void);

#endif
