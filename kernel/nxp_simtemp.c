#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>


static int __init simtemp_init(void){

    pr_info("Simtemp: Module Loaded\n");
    return 0;
}

static void __exit simtemp_exit(void){


    pr_info("Simtemp: Module Unloaded\n");
}

module_init(simtemp_init);
module_exit(simtemp_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Eduardo Francisco Sanchez Ocampo");
MODULE_DESCRIPTION("Temperature Simulation");

