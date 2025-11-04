#ifndef _NXP_SIMTEMP_H_
#define _NXP_SIMTEMP_H_

#include <linux/miscdevice.h>

struct simtemp_dev {
    struct miscdevice miscdev;
};

#endif