#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/random.h>

#include "nxp_simtemp.h"

#define DEVICE_NAME "nxp_simtemp"

static struct simtemp_dev simdev;

static const int sine_table[SINE_TABLE_SIZE] = {
      0, 157, 313, 469, 624, 778, 931, 1082, 1231, 1379, 1524, 1667, 1807, 1945, 2080, 2211, 2339, 2463, 2583, 2699,
   2810, 2917, 3019, 3116, 3208, 3294, 3375, 3450, 3520, 3583, 3641, 3692, 3737, 3776, 3809, 3835, 3854, 3867, 3873, 3873,
   3867, 3854, 3835, 3809, 3776, 3737, 3692, 3641, 3583, 3520, 3450, 3375, 3294, 3208, 3116, 3019, 2917, 2810, 2699, 2583,
   2463, 2339, 2211, 2080, 1945, 1807, 1667, 1524, 1379, 1231, 1082, 931, 778, 624, 469, 313, 157, 0, -157, -313, -469,
  -624, -778, -931, -1082, -1231, -1379, -1524, -1667, -1807, -1945, -2080, -2211, -2339, -2463, -2583, -2699, -2810, -2917,
  -3019, -3116, -3208, -3294, -3375, -3450, -3520, -3583, -3641, -3692, -3737, -3776, -3809, -3835, -3854, -3867, -3873, -3873,
  -3867, -3854, -3835, -3809, -3776, -3737, -3692, -3641, -3583, -3520, -3450, -3375, -3294, -3208, -3116, -3019, -2917, -2810,
  -2699, -2583, -2463, -2339, -2211, -2080, -1945, -1807, -1667, -1524, -1379, -1231, -1082, -931, -778, -624, -469, -313, -157, 0
};

static int simtemp_generate_temp(int mode)
{   
    int base = 43000;
    int noise = (prandom_u32() % 20) - 10; // ±10 mV
    int i = simdev.sample_count % SINE_TABLE_SIZE;
    int sine_value = sine_table[i];
    int temp;


    switch (mode) {
    case 0: // Sine wave without noise
        temp  = base + sine_value;
        break;
    case 1: // Sine wave with noise 
        temp = base + sine_value + noise;
        break;
    default:
        temp = base;
        break;

    }
    return (int)temp;
}

static enum hrtimer_restart simtemp_timer_callback(struct hrtimer *timer)
{
    int temp;

    temp = simtemp_generate_temp(simdev.mode);
    simdev.last_temp = temp;
    simdev.sample_count++;

    pr_debug("nxp_simtemp: timer -> temp=%d mC sample=%u\n",
             temp, simdev.sample_count);

    
    hrtimer_forward_now(timer, simdev.interval);
    return HRTIMER_RESTART;
}

static ssize_t nxp_simtemp_read(struct file *file, char __user *buf, size_t count, loff_t *ppos);

static const struct file_operations nxp_simtemp_fops = {
    .owner = THIS_MODULE,
    .read  = nxp_simtemp_read,
};


static ssize_t nxp_simtemp_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
    
    char temp_str[32];
    int len;
    int ret;

    if (*ppos > 0)
        return 0; 

    len = snprintf(temp_str, sizeof(temp_str), "%d\n", simdev.last_temp);


    ret = copy_to_user(buf, temp_str, len);
    if (ret)
        return -EFAULT;

    
    *ppos += len;
    return len;
}



static int __init simtemp_init(void){

    int device;

    simdev.miscdev.minor = MISC_DYNAMIC_MINOR;
    simdev.miscdev.name  = DEVICE_NAME;
    simdev.miscdev.fops  = &nxp_simtemp_fops;
    
    simdev.sample_count = 0;
    simdev.mode = 1;
    simdev.last_temp = 0;

    simdev.interval = ktime_set(0, TIMER_INTERVAL_MS * 1E6); 
    hrtimer_init(&simdev.timer, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
    simdev.timer.function = simtemp_timer_callback;
    hrtimer_start(&simdev.timer, simdev.interval, HRTIMER_MODE_REL);
    

    device = misc_register(&simdev.miscdev);
    
    if(device){
        pr_err("nxp_simtemp: Misc device fail registration");
        hrtimer_cancel(&simdev.timer);
    }
    pr_info("nxp_simtemp: Module /dev/%s Correctly loaded with %d ms\n", DEVICE_NAME, TIMER_INTERVAL_MS);
    return 0;
}

static void __exit simtemp_exit(void){

    hrtimer_cancel(&simdev.timer);
    misc_deregister(&simdev.miscdev);
    pr_info("nxp_simtemp: Module Unloaded\n");
}

module_init(simtemp_init);
module_exit(simtemp_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Eduardo Francisco Sanchez Ocampo");
MODULE_DESCRIPTION("Temperature Simulation");
MODULE_VERSION("V.3.0");
