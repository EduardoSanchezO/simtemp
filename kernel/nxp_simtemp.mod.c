#include <linux/build-salt.h>
#include <linux/module.h>
#include <linux/vermagic.h>
#include <linux/compiler.h>

BUILD_SALT;

MODULE_INFO(vermagic, VERMAGIC_STRING);
MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__section(.gnu.linkonce.this_module) = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};

#ifdef CONFIG_RETPOLINE
MODULE_INFO(retpoline, "Y");
#endif

static const struct modversion_info ____versions[]
__used __section(__versions) = {
	{ 0xdd8f8694, "module_layout" },
	{ 0xdd02ac5a, "misc_deregister" },
	{ 0x22e92418, "device_destroy" },
	{ 0xa0c6befa, "hrtimer_cancel" },
	{ 0xc5850110, "printk" },
	{ 0x978f9593, "misc_register" },
	{ 0xfbdfc558, "hrtimer_start_range_ns" },
	{ 0x1ee7d3cd, "hrtimer_init" },
	{ 0xb65e5a32, "class_destroy" },
	{ 0x66c68d3, "device_create_with_groups" },
	{ 0x2871e975, "__class_create" },
	{ 0xd9a5ea54, "__init_waitqueue_head" },
	{ 0x977f511b, "__mutex_init" },
	{ 0x92540fbf, "finish_wait" },
	{ 0x8c26d495, "prepare_to_wait_event" },
	{ 0x1000e51, "schedule" },
	{ 0xfe487975, "init_wait_entry" },
	{ 0xa1c76e0a, "_cond_resched" },
	{ 0x362ef408, "_copy_from_user" },
	{ 0xb44ad4b3, "_copy_to_user" },
	{ 0x69ad2f20, "kstrtouint" },
	{ 0xdecd0b29, "__stack_chk_fail" },
	{ 0x2276db98, "kstrtoint" },
	{ 0x3c3ff9fd, "sprintf" },
	{ 0xdc21e866, "hrtimer_forward" },
	{ 0x3eeb2322, "__wake_up" },
	{ 0xb43f9365, "ktime_get" },
	{ 0xfda9581f, "prandom_u32" },
	{ 0x409bcb62, "mutex_unlock" },
	{ 0x2ab7989d, "mutex_lock" },
	{ 0x2ea2c95c, "__x86_indirect_thunk_rax" },
	{ 0xbdfb6dbb, "__fentry__" },
};

MODULE_INFO(depends, "");


MODULE_INFO(srcversion, "87D6A9C28DA162AE8779F7E");
