#ifndef _NXP_SIMTEMP_H_
#define _NXP_SIMTEMP_H_

#include <linux/miscdevice.h>
#include <linux/hrtimer.h>
#include <linux/ktime.h>
#include <linux/mutex.h>
#include <linux/wait.h>
#include <linux/workqueue.h>
#include <linux/poll.h>

#define DEVICE_NAME "nxp_simtemp"
#define SINE_TABLE_SIZE 200
#define TIMER_INTERVAL_MS 1000
#define SIMTEMP_RING_SIZE  128

struct simtemp_sample {
    __u64 timestamp_ns;
    __s32 temp_mC;
    __u32 flags; 
} __attribute__((packed));

struct simtemp_dev {
    struct miscdevice miscdev;
    struct hrtimer timer;
    struct mutex lock;


    ktime_t interval;
    int last_temp;
    unsigned int sample_count;
    int mode; 

    struct simtemp_sample buffer[SIMTEMP_RING_SIZE];
    int head;
    int tail;
    int count;

    wait_queue_head_t wq;
};

#endif