#ifndef _NXP_SIMTEMP_H_
#define _NXP_SIMTEMP_H_

#include <linux/miscdevice.h>

#define SINE_TABLE_SIZE 200

struct simtemp_dev {
    struct miscdevice miscdev;
    unsigned int sample_count;
    int mode; 
};

#endif