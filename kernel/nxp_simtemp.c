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
    int noise = (prandom_u32() % 2000) - 1000; // ±100 mV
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
    bool alert = false;

    s.temp_mC = simtemp_generate_temp(simdev.mode);
    s.timestamp_ns = ktime_get_ns();
    s.flags = 1;

    mutex_lock(&simdev.lock);

    if (s.temp_mC >= simdev.threshold_mC) {
        s.flags |= SIMTEMP_FLAG_ALERT;
        simdev.alert_count++;
        alert = true;
    }

    

    if (simdev.count < SIMTEMP_RING_SIZE) {
        simdev.buffer[simdev.head] = s;
        simdev.head = (simdev.head + 1) % SIMTEMP_RING_SIZE;
        simdev.count++;
    } else {
        simdev.buffer[simdev.head] = s;
        simdev.head = (simdev.head + 1) % SIMTEMP_RING_SIZE;
        simdev.tail = (simdev.tail + 1) % SIMTEMP_RING_SIZE;
    }

    simdev.sample_count++;
    simdev.threshold_crossed = alert;

    mutex_unlock(&simdev.lock);

    wake_up_interruptible(&simdev.wq);

    hrtimer_forward_now(timer, ms_to_ktime(simdev.sampling_ms));
    
    return HRTIMER_RESTART;
}





static ssize_t nxp_simtemp_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
    
    struct simtemp_sample sample;
    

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

    if (copy_to_user(buf, &sample, sizeof(sample)))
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
    if (simdev.threshold_crossed)
        mask |= POLLPRI;
    mutex_unlock(&simdev.lock);

    return mask;
}

static long nxp_simtemp_ioctl(struct file *file, unsigned int cmd, unsigned long arg){
    struct simtemp_config cfg;

    switch (cmd) {

    case SIMTEMP_IOCTL_SET_CONFIG:
        if (copy_from_user(&cfg, (void __user *)arg, sizeof(cfg)))
            return -EFAULT;

        mutex_lock(&simdev.lock);
        simdev.sampling_ms = cfg.sampling_ms;
        simdev.threshold_mC = cfg.threshold_mC;
        mutex_unlock(&simdev.lock);

        break;

    case SIMTEMP_IOCTL_GET_CONFIG:
        mutex_lock(&simdev.lock);
        cfg.sampling_ms = simdev.sampling_ms;
        cfg.threshold_mC = simdev.threshold_mC;
        mutex_unlock(&simdev.lock);

        if (copy_to_user((void __user *)arg, &cfg, sizeof(cfg)))
            return -EFAULT;

        break;

    default:
        return -ENOTTY; 
    }

    return 0;
}

static const struct file_operations nxp_simtemp_fops = {
    .owner = THIS_MODULE,
    .read  = nxp_simtemp_read,
    .poll  = nxp_simtemp_poll,
    .unlocked_ioctl = nxp_simtemp_ioctl,
};

static ssize_t sampling_show(struct device *dev, struct device_attribute *attr, char *buf){
    return sprintf(buf, "%u\n", simdev.sampling_ms);
}

static ssize_t sampling_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count){
    unsigned int val;
    if (kstrtouint(buf, 10, &val))
        return -EINVAL;
    mutex_lock(&simdev.lock);
    simdev.sampling_ms = val;
    mutex_unlock(&simdev.lock);
    return count;
}

static ssize_t threshold_show(struct device *dev, struct device_attribute *attr, char *buf){
    return sprintf(buf, "%d\n", simdev.threshold_mC);
}

static ssize_t threshold_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count){
    int val;
    if (kstrtoint(buf, 10, &val))
        return -EINVAL;
    mutex_lock(&simdev.lock);
    simdev.threshold_mC = val;
    mutex_unlock(&simdev.lock);
    return count;
}

static ssize_t mode_show(struct device *dev, struct device_attribute *attr, char *buf){
    return sprintf(buf, "%d\n", simdev.mode);
}

static ssize_t mode_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count){
    int val;
    if (kstrtoint(buf, 10, &val))
        return -EINVAL;
    mutex_lock(&simdev.lock);
    simdev.mode = val;
    mutex_unlock(&simdev.lock);
    return count;
}

static ssize_t stats_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "samples=%d alerts=%d\n", simdev.sample_count, simdev.alert_count);
}

static DEVICE_ATTR_RW(sampling);
static DEVICE_ATTR_RW(threshold);
static DEVICE_ATTR_RW(mode);
static DEVICE_ATTR_RO(stats);

static struct attribute *simtemp_attrs[] = {
    &dev_attr_sampling.attr,
    &dev_attr_threshold.attr,
    &dev_attr_mode.attr,
    &dev_attr_stats.attr,
    NULL,
};
ATTRIBUTE_GROUPS(simtemp);

static int __init simtemp_init(void){

    int device;

    mutex_init(&simdev.lock);
    init_waitqueue_head(&simdev.wq);

    simdev.sampling_ms = 1000;
    simdev.threshold_mC = 40000;

    simdev.miscdev.minor = MISC_DYNAMIC_MINOR;
    simdev.miscdev.name  = DEVICE_NAME;
    simdev.miscdev.fops  = &nxp_simtemp_fops;
    
    simdev.mode = 1;
    simdev.head = simdev.tail = simdev.count = 0;
    simdev.alert_count = simdev.sample_count = 0;

    simdev.class = class_create(THIS_MODULE, DEVICE_NAME);

    if (IS_ERR(simdev.class))
        return PTR_ERR(simdev.class);
    
    simdev.device = device_create_with_groups(simdev.class, NULL, 0, NULL, simtemp_groups, DEVICE_NAME);
    if (IS_ERR(simdev.device)) {
        class_destroy(simdev.class);
        return PTR_ERR(simdev.device);
    }

   
    hrtimer_init(&simdev.timer, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
    simdev.timer.function = simtemp_timer_callback;
    hrtimer_start(&simdev.timer, ms_to_ktime(simdev.sampling_ms), HRTIMER_MODE_REL);
    

    device = misc_register(&simdev.miscdev);
    
    if(device){
        pr_err("nxp_simtemp: Misc device fail registration");
        hrtimer_cancel(&simdev.timer);
        device_destroy(simdev.class, 0);
        class_destroy(simdev.class);
    }
    pr_info("nxp_simtemp: Module /dev/%s Correctly loaded \n", DEVICE_NAME);
    return 0;
}

static void __exit simtemp_exit(void){

    hrtimer_cancel(&simdev.timer);
    misc_deregister(&simdev.miscdev);
    device_destroy(simdev.class, 0);
    class_destroy(simdev.class);
    pr_info("nxp_simtemp: Module Unloaded\n");
}

module_init(simtemp_init);
module_exit(simtemp_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Eduardo Francisco Sanchez Ocampo");
MODULE_DESCRIPTION("Temperature Simulation");
MODULE_VERSION("V.5.0");
