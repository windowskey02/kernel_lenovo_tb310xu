#include <linux/module.h>
#include <linux/build-salt.h>
#include <linux/vermagic.h>
#include <linux/compiler.h>

BUILD_SALT;

MODULE_INFO(vermagic, VERMAGIC_STRING);
MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__attribute__((section(".gnu.linkonce.this_module"))) = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};

MODULE_INFO(intree, "Y");

#ifdef CONFIG_RETPOLINE
MODULE_INFO(retpoline, "Y");
#endif

static const struct modversion_info ____versions[]
__used
__attribute__((section("__versions"))) = {
	{ 0xef5cf78b, "module_layout" },
	{ 0xf695e540, "wakeup_source_register" },
	{ 0x3f15f265, "wake_up_process" },
	{ 0x12a38747, "usleep_range" },
	{ 0x6091b333, "unregister_chrdev_region" },
	{ 0x2e2b40d2, "strncat" },
	{ 0x98cf60b3, "strlen" },
	{ 0x20c55ae0, "sscanf" },
	{ 0x91715312, "sprintf" },
	{ 0x28318305, "snprintf" },
	{ 0x8425acf7, "snd_soc_of_parse_card_name" },
	{ 0xc393442d, "snd_soc_jack_report" },
	{ 0x1ab9d7fe, "snd_soc_card_jack_new" },
	{ 0xd2744d44, "snd_jack_set_key" },
	{ 0xb21ef265, "snd_card_register" },
	{ 0x3a26ed11, "sched_clock" },
	{ 0x2072ee9b, "request_threaded_irq" },
	{ 0xefa80101, "regmap_write" },
	{ 0x2ab7b3af, "regmap_update_bits_base" },
	{ 0x84b077fc, "regmap_read" },
	{ 0x4be4d8b, "queue_work_on" },
	{ 0x7c32d0f0, "printk" },
	{ 0x95bd5c69, "pm_wakeup_ws_event" },
	{ 0x84709a46, "platform_get_resource" },
	{ 0x284da034, "platform_get_irq" },
	{ 0x50582daf, "platform_driver_unregister" },
	{ 0x21d9e0d1, "pinctrl_select_state" },
	{ 0x8b04f182, "pinctrl_lookup_state" },
	{ 0x9bef19b6, "of_property_read_variable_u32_array" },
	{ 0x34b94b9e, "of_match_device" },
	{ 0xa7c95314, "of_get_named_gpio_flags" },
	{ 0x58a3a7f4, "of_find_matching_node_and_match" },
	{ 0x654df5de, "nvmem_device_read" },
	{ 0xa6093a32, "mutex_unlock" },
	{ 0x41aed6e7, "mutex_lock" },
	{ 0x72cd0f7f, "mod_timer" },
	{ 0xab13ccf8, "kthread_create_on_node" },
	{ 0x2276db98, "kstrtoint" },
	{ 0x37befc70, "jiffies_to_msecs" },
	{ 0x15ba50a6, "jiffies" },
	{ 0xbc477a2, "irq_set_irq_type" },
	{ 0x8d8d1fe7, "irq_of_parse_and_map" },
	{ 0x79cf5987, "init_timer_key" },
	{ 0x33422396, "iio_read_channel_processed" },
	{ 0xc64f45db, "gpiod_set_debounce" },
	{ 0x1cae6c97, "gpio_to_desc" },
	{ 0xfcec0987, "enable_irq" },
	{ 0xa151a602, "driver_create_file" },
	{ 0x27bbf221, "disable_irq_nosync" },
	{ 0xed6e5c1e, "devm_snd_soc_register_card" },
	{ 0x13ca5624, "devm_request_threaded_irq" },
	{ 0x608af597, "devm_pinctrl_get" },
	{ 0xbff9c75a, "devm_nvmem_device_get" },
	{ 0xea6948ab, "devm_kmalloc" },
	{ 0xaa5b5d5e, "devm_kfree" },
	{ 0x97b1c80e, "devm_iio_channel_get" },
	{ 0x8c03d20c, "destroy_workqueue" },
	{ 0xf15e728e, "del_timer_sync" },
	{ 0xab043bd, "class_destroy" },
	{ 0xe3ec2f2b, "alloc_chrdev_region" },
	{ 0x8f678b07, "__stack_chk_guard" },
	{ 0xf0fdf6cb, "__stack_chk_fail" },
	{ 0xc2691649, "__pm_stay_awake" },
	{ 0x828fa67f, "__pm_relax" },
	{ 0x7ece9f4d, "__platform_driver_register" },
	{ 0x9a76f11f, "__mutex_init" },
	{ 0xdbd1083c, "__ll_sc___cmpxchg_case_mb_4" },
	{ 0x44b1d426, "__dynamic_pr_debug" },
	{ 0x866347, "__dynamic_dev_dbg" },
	{ 0xeae3dfd6, "__const_udelay" },
	{ 0x4820a02e, "__class_create" },
	{ 0x43a53735, "__alloc_workqueue_key" },
};

static const char __module_depends[]
__used
__attribute__((section(".modinfo"))) =
"depends=";


MODULE_INFO(srcversion, "920E83678A2ACFCEC513DE5");
