#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include "nxp_simtemp.h"

#define DEVICE_NAME "nxp_simtemp"

static ssize_t nxp_simtemp_read(struct file *file, char __user *buf, size_t count, loff_t *ppos);

static const struct file_operations nxp_simtemp_fops = {
    .owner = THIS_MODULE,
    .read  = nxp_simtemp_read,
};


static struct simtemp_dev simdev;


static ssize_t nxp_simtemp_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
    pr_info("nxp_simtemp Calling read()...");
    return 0;
}



static int __init simtemp_init(void){

    int device;

    simdev.miscdev.minor = MISC_DYNAMIC_MINOR;
    simdev.miscdev.name  = DEVICE_NAME;
    simdev.miscdev.fops  = &nxp_simtemp_fops;
    
    

    device = misc_register(&simdev.miscdev);
    
    if(device){
        pr_err("nxp_simtemp: Misc device fail registration");
    }
    pr_info("nxp_simtemp: Module /dev/%s Correctly loaded\n", DEVICE_NAME);
    return 0;
}

static void __exit simtemp_exit(void){

    misc_deregister(&simdev.miscdev);
    pr_info("nxp_simtemp: Module Unloaded\n");
}

module_init(simtemp_init);
module_exit(simtemp_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Eduardo Francisco Sanchez Ocampo");
MODULE_DESCRIPTION("Temperature Simulation");
MODULE_VERSION("V.1.0");
