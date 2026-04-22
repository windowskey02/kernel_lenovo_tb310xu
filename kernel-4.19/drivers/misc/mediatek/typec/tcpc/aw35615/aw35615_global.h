#ifndef _AW35615_GLOBAL_H_
#define _AW35615_GLOBAL_H_

#include <linux/i2c.h>
#include <linux/hrtimer.h>
#include <linux/semaphore.h>
#include <linux/workqueue.h>
#include <linux/regulator/consumer.h>

#include "Port.h"
#include "modules/dpm.h"
#include "../inc/tcpci.h"

#ifdef AW_KERNEL_VER_OVER_4_19_1
#include <linux/pm_wakeup.h>
#else
#include <linux/wakelock.h>
#endif

#ifdef AW_DEBUG
#include <linux/debugfs.h>

#define AW_HOSTCOMM_BUFFER_SIZE    64              // Length of the hostcomm buffer
#endif // AW_DEBUG

struct aw35615_chip
{
	struct i2c_client* client;
	struct mutex lock;
	struct tcpc_device *tcpc;
	struct tcpc_desc *tcpc_desc;
	AW_BOOL	is_vbus_present;

#ifdef AW_KERNEL_VER_OVER_4_19_1
	struct wakeup_source *aw35615_wakelock;          // Wake lock
#else
	struct wake_lock aw35615_wakelock;               // Wake lock
#endif

	struct semaphore suspend_lock;

#ifdef AW_DEBUG
	AW_U8 dbgTimerTicks;                           // Count of timer ticks
	AW_U8 dbgTimerRollovers;                       // Timer tick counter rollover counter
	AW_U8 dbgSMTicks;                              // Count of state machine ticks
	AW_U8 dbgSMRollovers;                          // State machine tick counter rollover counter
	char HostCommBuf[AW_HOSTCOMM_BUFFER_SIZE];     // Buffer used to communicate with HostComm
	struct dentry *debugfs_parent;                  // Parent for DebugFS entry
#endif // AW_DEBUG

	/* Internal config data */
	AW_S32 numRetriesI2C;

	/* GPIO */
	AW_S32 gpio_IntN;                              // INT_N GPIO pin
	AW_S32 gpio_IntN_irq;                          // IRQ assigned to INT_N GPIO pin

	/* Threads */
	struct work_struct sm_worker;                   // Main state machine actions
	struct workqueue_struct *highpri_wq;
	struct delayed_work init_delay_work;
	AW_BOOL queued;

	/* Timers */
	struct hrtimer sm_timer;

	/* Port Object */
	Port_t port;
	DevicePolicyPtr_t dpm;
};

extern struct aw35615_chip* g_chip;

struct aw35615_chip* aw35615_GetChip(void);         // Getter for the global chip structure
void aw35615_SetChip(struct aw35615_chip* newChip); // Setter for the global chip structure

#endif /* _AW35615_GLOBAL_H_ */

