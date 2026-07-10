#ifndef _COFRE_IOCTL_H
#define _COFRE_IOCTL_H

#include <linux/ioctl.h>

#define COFRE_MAGIC 'c'
#define COFRE_LOCK      _IOW(COFRE_MAGIC, 1, int)
#define COFRE_UNLOCK    _IOW(COFRE_MAGIC, 2, int)
#define COFRE_CLEAR     _IO(COFRE_MAGIC, 3)
#define COFRE_GET_SIZE  _IOR(COFRE_MAGIC, 4, int)
#define COFRE_GET_STATE _IOR(COFRE_MAGIC, 5, int)

#endif
