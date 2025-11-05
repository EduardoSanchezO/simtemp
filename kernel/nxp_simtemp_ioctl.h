#ifndef _NXP_SIMTEMP_IOCTL_H_
#define _NXP_SIMTEMP_IOCTL_H_

#include <linux/ioctl.h>

#define SIMTEMP_IOCTL_MAGIC 't' 

struct simtemp_config {
    unsigned int sampling_ms;
    int threshold_mC;
};


#define SIMTEMP_IOCTL_SET_CONFIG _IOW(SIMTEMP_IOCTL_MAGIC, 1, struct simtemp_config)
#define SIMTEMP_IOCTL_GET_CONFIG _IOR(SIMTEMP_IOCTL_MAGIC, 2, struct simtemp_config)

#endif