#ifndef _NXP_SIMTEMP_H_
#define _NXP_SIMTEMP_H_

#include <linux/miscdevice.h>
#include <linux/hrtimer.h>
#include <linux/ktime.h>

#define SINE_TABLE_SIZE 200
#define TIMER_INTERVAL_MS 1000

struct simtemp_dev {
    struct miscdevice miscdev;
    struct hrtimer timer;
    ktime_t interval;
    int last_temp;
    unsigned int sample_count;
    int mode; 
};

#endif