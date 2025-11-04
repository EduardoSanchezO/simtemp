#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/random.h>

#include "nxp_simtemp.h"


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
    struct simtemp_sample s;
    int temp;

    temp = simtemp_generate_temp(simdev.mode);
    simdev.last_temp = temp;
    simdev.sample_count++;

    s.temp_mC = temp;
    s.timestamp_ns = ktime_get_ns();
    s.flags = 0;

    mutex_lock(&simdev.lock);

    if (simdev.count == SIMTEMP_RING_SIZE) {
        simdev.tail = (simdev.tail + 1) % SIMTEMP_RING_SIZE;
        simdev.count--;
    }

    simdev.buffer[simdev.head] = s;
    simdev.head = (simdev.head + 1) % SIMTEMP_RING_SIZE;
    simdev.count++;

    mutex_unlock(&simdev.lock);

    wake_up_interruptible(&simdev.wq);

    hrtimer_forward_now(timer, simdev.interval);
    
    return HRTIMER_RESTART;
}





static ssize_t nxp_simtemp_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
    
    struct simtemp_sample sample;
    int ret;

    if (*ppos > 0)
        return 0; 

    if (wait_event_interruptible(simdev.wq, simdev.count > 0))
        return -ERESTARTSYS;

    mutex_lock(&simdev.lock);

    if (simdev.count == 0) {
        mutex_unlock(&simdev.lock);
        return 0;
    }
    
    sample = simdev.buffer[simdev.tail];
    simdev.tail = (simdev.tail + 1) % SIMTEMP_RING_SIZE;
    simdev.count--;

    mutex_unlock(&simdev.lock);

    if (count < sizeof(sample))
        return -EINVAL;

    ret = copy_to_user(buf, &sample, sizeof(sample));
    if (ret)
        return -EFAULT;

    
    
    return sizeof(sample);
}

static __poll_t nxp_simtemp_poll(struct file *file, poll_table *wait)
{
    __poll_t mask = 0;

    poll_wait(file, &simdev.wq, wait);

    mutex_lock(&simdev.lock);
    if (simdev.count > 0)
        mask |= POLLIN | POLLRDNORM;
    mutex_unlock(&simdev.lock);

    return mask;
}

static const struct file_operations nxp_simtemp_fops = {
    .owner = THIS_MODULE,
    .read  = nxp_simtemp_read,
    .poll  = nxp_simtemp_poll,
};



static int __init simtemp_init(void){

    int device;

    simdev.miscdev.minor = MISC_DYNAMIC_MINOR;
    simdev.miscdev.name  = DEVICE_NAME;
    simdev.miscdev.fops  = &nxp_simtemp_fops;
    
    simdev.sample_count = 0;
    simdev.mode = 1;
    simdev.last_temp = 0;

    simdev.head = 0;
    simdev.tail = 0;
    simdev.count = 0;

    mutex_init(&simdev.lock);
    init_waitqueue_head(&simdev.wq);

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
MODULE_VERSION("V.4.0");
