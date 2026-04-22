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
	{ 0xd90043b5, "vm_zone_stat" },
	{ 0x9477552a, "vm_node_stat" },
	{ 0x733df7c3, "vm_event_states" },
	{ 0x1e68ce14, "trace_seq_putc" },
	{ 0x11caddc7, "trace_seq_printf" },
	{ 0x5a53d8ae, "trace_raw_output_prep" },
	{ 0xdaddbd5a, "trace_handle_return" },
	{ 0xe92e60de, "trace_event_reg" },
	{ 0xd5f4d14f, "trace_event_raw_init" },
	{ 0xf437a038, "trace_event_ignore_this_pid" },
	{ 0x2c24c2ad, "trace_event_buffer_reserve" },
	{ 0xc91c086b, "trace_event_buffer_commit" },
	{ 0xedf5de32, "trace_define_field" },
	{ 0xde9360ba, "totalram_pages" },
	{ 0xd4c14632, "system_unbound_wq" },
	{ 0x48cedfa9, "seq_puts" },
	{ 0x4f69dd75, "seq_putc" },
	{ 0x1a6c8e8c, "seq_printf" },
	{ 0xaeca7f89, "queue_delayed_work_on" },
	{ 0xf70e4a4d, "preempt_schedule_notrace" },
	{ 0xdaaa7d38, "perf_trace_run_bpf_submit" },
	{ 0x2e21ffae, "perf_trace_buf_alloc" },
	{ 0x3943e6bb, "param_set_ulong" },
	{ 0x71c5ccd, "param_set_uint" },
	{ 0x354582dd, "param_ops_int" },
	{ 0xd97a9605, "param_get_ulong" },
	{ 0xd0c2503d, "param_get_uint" },
	{ 0x47c4f7fc, "nr_swap_pages" },
	{ 0x17de3d5, "nr_cpu_ids" },
	{ 0xdf1f2919, "mtk_get_gpu_memory_usage" },
	{ 0x4829a47e, "memcpy" },
	{ 0x8f45e714, "ion_mm_heap_total_memory" },
	{ 0x79cf5987, "init_timer_key" },
	{ 0xb733cd0, "init_task" },
	{ 0x51bbeaf4, "event_triggers_call" },
	{ 0x253af43d, "delayed_work_timer_fn" },
	{ 0xa1e0307f, "cpumask_next" },
	{ 0x7a2af7b4, "cpu_number" },
	{ 0xa81e56de, "contig_page_data" },
	{ 0xec306b1c, "cancel_delayed_work_sync" },
	{ 0xb689e61a, "bpf_trace_run3" },
	{ 0x3812050a, "_raw_spin_unlock_irqrestore" },
	{ 0x301fa007, "_raw_spin_unlock" },
	{ 0x51760917, "_raw_spin_lock_irqsave" },
	{ 0xdbf17652, "_raw_spin_lock" },
	{ 0x8f678b07, "__stack_chk_guard" },
	{ 0xf0fdf6cb, "__stack_chk_fail" },
	{ 0x2469810f, "__rcu_read_unlock" },
	{ 0x8d522714, "__rcu_read_lock" },
	{ 0x7ecb001b, "__per_cpu_offset" },
	{ 0x16624d6e, "__cpu_online_mask" },
};

static const char __module_depends[]
__used
__attribute__((section(".modinfo"))) =
"depends=";


MODULE_INFO(srcversion, "F689AC4587A072E912F9DD9");
