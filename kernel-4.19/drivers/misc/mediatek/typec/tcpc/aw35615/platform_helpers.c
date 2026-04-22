#include <linux/kernel.h>
#include <linux/stat.h>
#include <linux/types.h>
#include <linux/i2c.h>
#include <linux/time.h>
#include <linux/errno.h>
#include <linux/hrtimer.h>
#include <linux/workqueue.h>
#include <linux/delay.h>
#include <linux/of_device.h>
#include <linux/of_gpio.h>
#include <linux/gpio.h>
#include <linux/interrupt.h>
#include <linux/of_irq.h>
#include <linux/slab.h>
#include <linux/uaccess.h>

#include "aw35615_global.h"     // Chip structure access

#ifdef AW_KERNEL_VER_OVER_4_19_1
#include <linux/pm_wakeup.h>
#include <linux/sched/clock.h>
#else
#include <linux/wakelock.h>
#endif

#include "core.h"               // Core access
#include "platform_helpers.h"
#include "platform.h"

#include "modules/HostComm.h"
#include "Log.h"
#include "PD_Types.h"           // State Log states
#include "TypeC_Types.h"        // State Log states
#include "sysfs_header.h"

void stop_usb_host(struct aw35615_chip* chip);
void start_usb_host(struct aw35615_chip* chip, bool ss);
void stop_usb_peripheral(struct aw35615_chip* chip);
void start_usb_peripheral(struct aw35615_chip* chip);

void handle_core_event(AW_U32 event, AW_U8 portId,
		void *usr_ctx, void *app_ctx);
/*****************************************************************************/
/*****************************************************************************/
/************************        GPIO Interface         **********************/
/*****************************************************************************/
/*****************************************************************************/
// Name of the INT_N interrupt in the Device Tree
const char* AW_DT_INTERRUPT_INTN =    "aw_interrupt_int_n";

// Name of the Int_N GPIO pin in the Device Tree
#define AW_DT_GPIO_INTN               "awinic,int_n"

/* Internal forward declarations */
static irqreturn_t _aw_isr_intn(int irq, void *dev_id);
static void work_function(struct work_struct *work);
static enum hrtimer_restart aw_sm_timer_callback(struct hrtimer *timer);

const AW_U8 aw35615_reg_access[AW35615_REG_MAX] = {
	[regDeviceID]   = (REG_RD_ACCESS),
	[regSwitches0]  = (REG_RD_ACCESS | REG_WR_ACCESS),
	[regSwitches1]  = (REG_RD_ACCESS | REG_WR_ACCESS),
	[regMeasure]    = (REG_RD_ACCESS | REG_WR_ACCESS),
	[regSlice]      = (REG_RD_ACCESS | REG_WR_ACCESS),
	[regControl0]   = (REG_RD_ACCESS | REG_WR_ACCESS),
	[regControl1]   = (REG_RD_ACCESS | REG_WR_ACCESS),
	[regControl2]   = (REG_RD_ACCESS | REG_WR_ACCESS),
	[regControl3]   = (REG_RD_ACCESS | REG_WR_ACCESS),
	[regMask]       = (REG_RD_ACCESS | REG_WR_ACCESS),
	[regPower]      = (REG_RD_ACCESS | REG_WR_ACCESS),
	[regReset]      = (REG_WR_ACCESS),
	[regOCPreg]     = (REG_RD_ACCESS | REG_WR_ACCESS),
	[regMaska]      = (REG_RD_ACCESS | REG_WR_ACCESS),
	[regMaskb]      = (REG_RD_ACCESS | REG_WR_ACCESS),
	[regControl4]   = (REG_RD_ACCESS | REG_WR_ACCESS),
	[regControl5]   = (REG_RD_ACCESS | REG_WR_ACCESS),
	[regVdl]        = (REG_RD_ACCESS),
	[regVdh]        = (REG_RD_ACCESS),
	[regStatus0a]   = (REG_RD_ACCESS),
	[regStatus1a]   = (REG_RD_ACCESS),
	[regInterrupta] = (REG_RD_ACCESS),
	[regInterruptb] = (REG_RD_ACCESS),
	[regStatus0]    = (REG_RD_ACCESS),
	[regStatus1]    = (REG_RD_ACCESS),
	[regInterrupt]  = (REG_RD_ACCESS),
	[regFIFO]       = (REG_RD_ACCESS | REG_WR_ACCESS),
};

AW_S32 aw_InitializeGPIO(void)
{
	AW_S32 ret = 0;
	struct device_node* node;
	struct aw35615_chip* chip = aw35615_GetChip();

	if (!chip) {
		pr_err("AWINIC  %s - Error: Chip structure is NULL!\n", __func__);
		return -ENOMEM;
	}

	/* Get our device tree node */
	node = chip->client->dev.of_node;

#ifdef AW_KERNEL_VER_OVER_4_19_1
	chip->aw35615_wakelock = wakeup_source_create("aw35615wakelock");
	wakeup_source_add(chip->aw35615_wakelock);
#else
	wake_lock_init(&chip->aw35615_wakelock, WAKE_LOCK_SUSPEND,
			"aw35615wakelock");
#endif

	chip->gpio_IntN = of_get_named_gpio(node, AW_DT_GPIO_INTN, 0);
	if (!gpio_is_valid(chip->gpio_IntN)) {
		dev_err(&chip->client->dev, "%s - Error: Could not get named GPIO for \
				Int_N! Error code: %d\n", __func__, chip->gpio_IntN);
		return chip->gpio_IntN;
	}

	/*
	 * Request our GPIO to reserve it in the system - this should help
	 * ensure we have exclusive access (not guaranteed)
	 */
	ret = gpio_request(chip->gpio_IntN, AW_DT_GPIO_INTN);
	if (ret < 0) {
		dev_err(&chip->client->dev, "%s - Error: Could not request GPIO for \
				Int_N! Error code: %d\n", __func__, ret);
		return ret;
	}

	ret = gpio_direction_input(chip->gpio_IntN);
	if (ret < 0) {
		dev_err(&chip->client->dev, "%s - Error: Could not set GPIO direction \
				to input for Int_N! Error code: %d\n", __func__, ret);
		return ret;
	}

	AW_LOG(" INT_N GPIO initialized as pin '%d'\n",
			chip->gpio_IntN);

	return 0;
}

AW_BOOL aw_GPIO_Get_IntN(void)
{
	AW_S32 ret = 0;
	struct aw35615_chip* chip = aw35615_GetChip();
	if (!chip)
	{
		pr_err("AWINIC  %s - Error: Chip structure is NULL!\n", __func__);
		return false;
	}
	else
	{
		/*
		 * If your system routes GPIO calls through a queue of some kind, then
		 * it may need to be able to sleep. If so, this call must be used.
		 */
		if (gpio_cansleep(chip->gpio_IntN))
		{
			ret = !gpio_get_value_cansleep(chip->gpio_IntN);
		}
		else
		{
			ret = !gpio_get_value(chip->gpio_IntN); // Int_N is active low
		}
		return (ret != 0);
	}
}

void aw_GPIO_Cleanup(void)
{
	struct aw35615_chip* chip = aw35615_GetChip();

	if (!chip) {
		pr_err("AWINIC  %s - Error: Chip structure is NULL!\n", __func__);
		return;
	}

	// -1 indicates that we don't have an IRQ to free
	if (gpio_is_valid(chip->gpio_IntN) && chip->gpio_IntN_irq != -1) {
		devm_free_irq(&chip->client->dev, chip->gpio_IntN_irq, chip);
	}

#ifdef AW_KERNEL_VER_OVER_4_19_1
	wakeup_source_remove(chip->aw35615_wakelock);
	wakeup_source_destroy(chip->aw35615_wakelock);
#else
	wake_lock_destroy(&chip->aw35615_wakelock);
#endif

	if (gpio_is_valid(chip->gpio_IntN)) {
		gpio_free(chip->gpio_IntN);
	}
}

/*****************************************************************************/
/*****************************************************************************/
/************************         I2C Interface         **********************/
/*****************************************************************************/
/*****************************************************************************/
int DeviceWrite(Port_t *port, AW_U8 reg_addr,
		AW_U8 length, AW_U8* buf)
{
	struct aw35615_chip* chip =
		container_of(port, struct aw35615_chip, port);
	int ret = 0;
	unsigned char *wdbuf;

	wdbuf = kmalloc(length+1, GFP_KERNEL);
	if (wdbuf == NULL) {
		pr_err("%s: can not allocate memory\n", __func__);
		return -ENOMEM;
	}

	wdbuf[0] = reg_addr;
	memcpy(&wdbuf[1], buf, length);

	ret = i2c_master_send(chip->client, wdbuf, length+1);
	if (ret < 0)
		pr_err("%s: i2c master send error\n", __func__);

	kfree(wdbuf);

	return ret;
}
int DeviceRead(Port_t *port, AW_U8 reg_addr,
		AW_U8 length, AW_U8* buf)
{
	struct aw35615_chip* chip =
		container_of(port, struct aw35615_chip, port);
	int ret = 0;
	unsigned char *rdbuf = NULL;

	struct i2c_msg msgs[] = {
		{
			.addr	= chip->client->addr,
			.flags	= 0,
			.len	= 1,
			.buf	= &reg_addr,
		},
		{
			.addr	= chip->client->addr,
			.flags	= I2C_M_RD,
			.len	= length,
		},
	};

	rdbuf = kmalloc(length, GFP_KERNEL);
	if (rdbuf == NULL) {
		pr_err("%s: can not allocate memory\n", __func__);
		return  -ENOMEM;
	}

	msgs[1].buf = rdbuf;

	if (chip->client == NULL) {
		pr_err("msg %s i2c client is NULL\n", __func__);
		return -ENODEV;
		kfree(rdbuf);
	}

	ret = i2c_transfer(chip->client->adapter,
			msgs, sizeof(msgs)/sizeof(msgs[0]));
	if (ret < 0)
		pr_err("msg %s i2c read error: %d\n", __func__, ret);
	if (buf != NULL)
		memcpy(buf, rdbuf, length);
	kfree(rdbuf);

	return ret;
}

AW_BOOL aw_I2C_WriteData(AW_U8 address, AW_U8 length, AW_U8* data)
{
	AW_S32 i = 0;
	AW_S32 ret = 0;

	struct aw35615_chip* chip = aw35615_GetChip();
	if (chip == NULL || chip->client == NULL || data == NULL)
	{
		pr_err("%s - Error: %s is NULL!\n", __func__,
				(chip == NULL ? "Internal chip structure"
				 : (chip->client == NULL ? "I2C Client"
					 : "Write data buffer")));
		return AW_FALSE;
	}

	mutex_lock(&chip->lock);

	// Retry on failure up to the retry limit
	for (i = 0; i <= chip->numRetriesI2C; i++)
	{
		ret = DeviceWrite(&chip->port, address, length, data);
		if (ret < 0)
		{
			// Errors report as negative
			dev_err(&chip->client->dev,
					"%s - I2C error block writing byte data. Address: \
					'0x%02x', Return: '%d'.  Attempt #%d / %d...\n", __func__,
					address, ret, i, chip->numRetriesI2C);
		}
		else
		{
			// Successful i2c writes should always return 0
			break;
		}
	}

	mutex_unlock(&chip->lock);

	return (ret >= 0);
}

AW_BOOL aw_I2C_ReadData(AW_U8 address, AW_U8* data)
{
	AW_S32 i = 0;
	AW_S32 ret = 0;

	struct aw35615_chip* chip = aw35615_GetChip();
	if (chip == NULL || chip->client == NULL || data == NULL)
	{
		pr_err("%s - Error: %s is NULL!\n", __func__,
				(chip == NULL ? "Internal chip structure"
				 : (chip->client == NULL ? "I2C Client"
					 : "read data buffer")));
		return AW_FALSE;
	}

	mutex_lock(&chip->lock);

	// Retry on failure up to the retry limit
	for (i = 0; i <= chip->numRetriesI2C; i++)
	{
		// Read a byte of data from address
		ret = DeviceRead(&chip->port, (u8)address, 1, data);

		if (ret < 0)
		{
			// Errors report as a negative 32-bit value
			dev_err(&chip->client->dev,
					"%s - I2C error reading byte data. Address: '0x%02x', \
					Return: '%d'.  Attempt #%d / %d...\n", __func__,
					address, ret, i, chip->numRetriesI2C);
		}
	}

	mutex_unlock(&chip->lock);

	return (ret >= 0);
}

AW_BOOL aw_I2C_ReadBlockData(AW_U8 address, AW_U8 length, AW_U8* data)
{
	AW_S32 i = 0;
	AW_S32 ret = 0;

	struct aw35615_chip* chip = aw35615_GetChip();
	if (chip == NULL || chip->client == NULL || data == NULL)
	{
		pr_err("%s - Error: %s is NULL!\n", __func__,
				(chip == NULL ? "Internal chip structure"
				 : (chip->client == NULL ? "I2C Client"
					 : "block read data buffer")));
		return AW_FALSE;
	}

	mutex_lock(&chip->lock);

	// Retry on failure up to the retry limit
	for (i = 0; i <= chip->numRetriesI2C; i++)
	{
		// Read a block of byte data from address
		ret = DeviceRead(&chip->port, (u8)address, (u8)length, (u8*)data);

		if (ret < 0)
		{
			// Errors report as a negative 32-bit value
			dev_err(&chip->client->dev,
					"%s - I2C error block reading byte data. Address: \
					'0x%02x', Return: '%d'.  Attempt #%d / %d...\n", __func__,
					address, ret, i, chip->numRetriesI2C);
		}
		else if (ret != length)
		{
			// Slave didn't provide the full read response
			dev_err(&chip->client->dev,
					"%s - Error: Block read request of %u bytes truncated \
					to %u bytes.\n", __func__,
					length, I2C_SMBUS_BLOCK_MAX);
		}
		else
		{
			// Success, don't retry
			break;
		}
	}

	mutex_unlock(&chip->lock);

	return (ret == length);
}


/*****************************************************************************/
/*****************************************************************************/
/************************        Timer Interface        **********************/
/*****************************************************************************/
/*****************************************************************************/

/*******************************************************************************
 * Function:        _aw_TimerHandler
 * Input:           timer: hrtimer struct to be handled
 * Return:          HRTIMER_RESTART to restart the timer, or HRTIMER_NORESTART otherwise
 * Description:     Ticks state machine timer counters and rearms itself
 ********************************************************************************/

// Get the max value that we can delay in 10us increments at compile time
static const AW_U32 MAX_DELAY_10US = (UINT_MAX / 10);
void aw_Delay10us(AW_U32 delay10us)
{
	AW_U32 us = 0;
	if (delay10us > MAX_DELAY_10US)
	{
		pr_err("%s - Error: Delay of '%u' is too long! Must be less \
				than '%u'.\n", __func__, delay10us, MAX_DELAY_10US);
		return;
	}

	// Convert to microseconds (us)
	us = delay10us * 10;
	// Best practice is to use udelay() for < ~10us times
	if (us <= 10)
	{
		// BLOCKING delay for < 10us
		udelay(us);
	}
	// Best practice is to use usleep_range() for 10us-20ms
	else if (us < 20000)
	{
		/*
		 * TODO - optimize this range, probably per-platform
		 * Non-blocking sleep for at least the requested time,
		 * and up to the requested time + 10%
		 */
		usleep_range(us, us + (us / 10));
	}
	// Best practice is to use msleep() for > 20ms
	else
	{
		// Convert to ms. Non-blocking, low-precision sleep
		msleep(us / 1000);
	}
}

/*******************************************************************************
 * Function:        aw_Sysfs_Handle_Read
 * Input:           output: Buffer to which the output will be written
 * Return:          Number of chars written to output
 * Description:     Reading this file will output the most recently saved hostcomm output buffer
 * NOTE: Not used right now - separate functions for state logs.
 ********************************************************************************/
// Arbitrary temp buffer for parsing out driver data to sysfs
#define AW_MAX_BUF_SIZE 256

static ssize_t aw35615_reg_show(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	ssize_t len = 0;
	int ret = 0;
	AW_U8 val = 0;
	AW_U8 i = 0;
	struct aw35615_chip* chip = aw35615_GetChip();

	for (i = 0; i < AW35615_REG_MAX; i++) {
		if (!(aw35615_reg_access[i] & REG_RD_ACCESS))
			continue;
		ret = DeviceRead(&chip->port, i, 1, &val);
		if (ret < 0) {
			pr_err("error: read register fail\n");
			return len;
		}
		len += snprintf(buf + len, PAGE_SIZE - len,
			"reg[0x%02X]=0x%02X\n", i, val);
	}

	return len;
}

static ssize_t aw35615_reg_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t count)
{
	int ret = 0;
	AW_U32 databuf[2] = {0};
	AW_U8 reg_addr = 0;
	AW_U8 reg_data = 0;
	struct aw35615_chip* chip = aw35615_GetChip();

	if (sscanf(buf, "%x %x", &databuf[0], &databuf[1]) == 2) {
		reg_addr = (AW_U8) databuf[0];
		reg_data = (AW_U8) databuf[1];
		if (aw35615_reg_access[reg_addr] & REG_WR_ACCESS) {
			ret = DeviceWrite(&chip->port, reg_addr, 1, &reg_data);
			if (ret < 0)
				pr_err("error: write register fail\n");
		} else {
			AW_LOG("no permission to write 0x%04X register\n", reg_addr);
		}
	}

	return count;
}

/* Reinitialize the AW35615 */
static ssize_t _aw_Sysfs_Reinitialize_aw35615(struct device* dev,
		struct device_attribute* attr, char* buf)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	if (chip == NULL)
	{
		return sprintf(buf,
				"AW35615 Error: Internal chip structure pointer is NULL!\n");
	}

	/* Make sure that we are doing this in a thread-safe manner */
	/* Waits for current IRQ handler to return, then disables it */
	disable_irq(chip->gpio_IntN_irq);

	core_initialize(&chip->port);
	pr_debug ("AWINIC  %s - Core is initialized!\n", __func__);
	core_enable_typec(&chip->port, AW_TRUE);
	pr_debug ("AWINIC  %s - Type-C State Machine is enabled!\n", __func__);

	enable_irq(chip->gpio_IntN_irq);

	return sprintf(buf, "AW35615 Reinitialized!\n");
}

#ifdef AW_DEBUG
static ssize_t hcom_show(struct device *dev, struct device_attribute *attr,
		char *buf)
{
	AW_U8 *outBuf = HCom_OutBuf();
	memcpy(buf, outBuf, HCMD_SIZE);
	return HCMD_SIZE;
}

static ssize_t hcom_store(struct device *dev, struct device_attribute *attr,
		const char *buf, size_t count)
{
	AW_U8 *inBuf  = HCom_InBuf();
	memcpy(inBuf, buf, HCMD_SIZE);
	HCom_Process();
	return HCMD_SIZE;
}
#endif /* AW_DEBUG */

static ssize_t typec_state_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	if (chip->port.ConnState < NUM_TYPEC_STATES) {
		return sprintf(buf, "%d %s\n", chip->port.ConnState,
				TYPEC_STATE_TBL[chip->port.ConnState]);
	}
	return 0;
}

static ssize_t pe_state_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	if (chip->port.PolicyState < NUM_PE_STATES) {
		return sprintf(buf, "%d %s\n", chip->port.PolicyState,
				PE_STATE_TBL[chip->port.PolicyState]);
	}
	return 0;
}

static ssize_t port_type_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	return sprintf(buf, "%d\n", chip->port.PortConfig.PortType);
}

static ssize_t cc_term_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct aw35615_chip* chip = aw35615_GetChip();

	return sprintf(buf, "%s\n", CC_TERM_TBL[chip->port.CCTerm % NUM_CC_TERMS]);
}

static ssize_t vconn_term_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct aw35615_chip* chip = aw35615_GetChip();

	return sprintf(buf, "%s\n",
			CC_TERM_TBL[chip->port.VCONNTerm % NUM_CC_TERMS]);
}

static ssize_t cc_pin_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct aw35615_chip* chip = aw35615_GetChip();

	return sprintf(buf, "%s\n",
			(chip->port.CCPin == CC1) ? "CC1" :
			(chip->port.CCPin == CC2) ? "CC2" : "None");
}

static ssize_t pwr_role_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	return sprintf(buf, "%s\n",
			chip->port.PolicyIsSource == AW_TRUE ? "Source" : "Sink");
}

static ssize_t data_role_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	return sprintf(buf, "%s\n",
			chip->port.PolicyIsDFP == AW_TRUE ? "DFP" : "UFP");
}

static ssize_t vconn_source_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	return sprintf(buf, "%d\n", chip->port.IsVCONNSource);
}

static ssize_t pe_enabled_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	return sprintf(buf, "%d\n", chip->port.USBPDEnabled);
}

static ssize_t pe_enabled_store(struct device *dev,
		struct device_attribute *attr,
		const char *buf, size_t count)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	int enabled;
	if (sscanf(buf, "%d", &enabled)) {
		chip->port.USBPDEnabled = enabled;
	}
	return count;
}

static ssize_t pd_specrev_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	int len = 0;
	len = sprintf(buf, "3\n");

	return len;
}

static ssize_t sink_op_power_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	return sprintf(buf, "%d\n", chip->port.PortConfig.SinkRequestOpPower);
}

static ssize_t sink_op_power_store(struct device *dev,
		struct device_attribute *attr,
		const char *buf, size_t count)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	int op_pwr;
	if (sscanf(buf, "%d", &op_pwr)) {
		chip->port.PortConfig.SinkRequestOpPower = op_pwr;
	}
	return count;
}

static ssize_t sink_max_power_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	return sprintf(buf, "%d\n", chip->port.PortConfig.SinkRequestMaxPower);
}

static ssize_t sink_max_power_store(struct device *dev,
		struct device_attribute *attr,
		const char *buf, size_t count)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	int snk_pwr;
	if (sscanf(buf, "%d", &snk_pwr)) {
		chip->port.PortConfig.SinkRequestMaxPower = snk_pwr;
	}
	return count;
}

static ssize_t src_current_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	return sprintf(buf, "%d\n", chip->port.SourceCurrent);
}

static ssize_t src_current_store(struct device *dev,
		struct device_attribute *attr,
		const char *buf, size_t count)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	int src_cur;
	if (sscanf(buf, "%d", &src_cur)) {
		core_set_advertised_current(&chip->port, src_cur);
	}
	return count;
}

static ssize_t snk_current_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	return sprintf(buf, "%d\n", chip->port.SinkCurrent);
}

static ssize_t snk_current_store(struct device *dev,
		struct device_attribute *attr,
		const char *buf, size_t count)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	int amp;
	if (sscanf(buf, "%d", &amp)) {
		chip->port.SinkCurrent = amp;
	}

	return count;
}

static ssize_t acc_support_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	return sprintf(buf, "%d\n", chip->port.PortConfig.audioAccSupport);
}

static ssize_t acc_support_store(struct device *dev,
		struct device_attribute *attr,
		const char *buf, size_t count)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	if (buf[0] == '1') {
		chip->port.PortConfig.audioAccSupport = AW_TRUE;
	} else if (buf[0] == '0') {
		chip->port.PortConfig.audioAccSupport = AW_FALSE;
	}
	return count;
}

static ssize_t src_pref_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	return sprintf(buf, "%d\n", chip->port.PortConfig.SrcPreferred);
}

static ssize_t src_pref_store(struct device *dev,
		struct device_attribute *attr,
		const char *buf, size_t count)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	if (buf[0] == '1') {
		chip->port.PortConfig.SrcPreferred = AW_TRUE;
		chip->port.PortConfig.SnkPreferred = AW_FALSE;
	} else if (buf[0] == '0'){
		chip->port.PortConfig.SrcPreferred = AW_FALSE;
	}
	return count;
}

static ssize_t snk_pref_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	return sprintf(buf, "%d\n", chip->port.PortConfig.SnkPreferred);
}

static ssize_t snk_pref_store(struct device *dev,
		struct device_attribute *attr,
		const char *buf, size_t count)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	if (buf[0] == '1') {
		chip->port.PortConfig.SnkPreferred = AW_TRUE;
		chip->port.PortConfig.SrcPreferred = AW_FALSE;
	} else if (buf[0] == '0'){
		chip->port.PortConfig.SnkPreferred = AW_FALSE;
	}

	return count;
}

static ssize_t pdo_set_store(struct device *dev,
		struct device_attribute *attr,
		const char *buf, size_t count)
{
	int obj_num, obj_cur;

	sscanf(buf, "%d %d", &obj_num, &obj_cur);
	if (obj_num <= 5) {
		aw_set_pdo((AW_U16)obj_num, (AW_U16)obj_cur);
	} else {
		aw_set_apdo((AW_U16)obj_num, (AW_U16)obj_cur);
	}

	return count;
}

static DEVICE_ATTR(reg, S_IRUGO | S_IWUSR, aw35615_reg_show, aw35615_reg_store);

// Define our device attributes to export them to sysfs
static DEVICE_ATTR(reinitialize, S_IRUSR | S_IRGRP | S_IROTH,
		_aw_Sysfs_Reinitialize_aw35615, NULL);

#ifdef AW_DEBUG
static DEVICE_ATTR(hostcom, S_IRUGO | S_IWUSR, hcom_show, hcom_store);
#endif /* AW_DEBUG */

static DEVICE_ATTR(typec_state, S_IRUGO | S_IWUSR, typec_state_show, 0);
static DEVICE_ATTR(port_type, S_IRUGO | S_IWUSR, port_type_show, 0);
static DEVICE_ATTR(cc_term, S_IRUGO | S_IWUSR, cc_term_show, 0);
static DEVICE_ATTR(vconn_term, S_IRUGO | S_IWUSR, vconn_term_show, 0);
static DEVICE_ATTR(cc_pin, S_IRUGO | S_IWUSR, cc_pin_show, 0);

static DEVICE_ATTR(pe_state, S_IRUGO | S_IWUSR, pe_state_show, 0);
static DEVICE_ATTR(pe_enabled, S_IRUGO | S_IWUSR, pe_enabled_show,
		pe_enabled_store);
static DEVICE_ATTR(pwr_role, S_IRUGO | S_IWUSR, pwr_role_show, 0);
static DEVICE_ATTR(data_role, S_IRUGO | S_IWUSR, data_role_show, 0);
static DEVICE_ATTR(pd_specrev, S_IRUGO | S_IWUSR, pd_specrev_show, 0);
static DEVICE_ATTR(vconn_source, S_IRUGO | S_IWUSR, vconn_source_show, 0);

static DEVICE_ATTR(sink_op_power, S_IRUGO | S_IWUSR,
		sink_op_power_show, sink_op_power_store);
static DEVICE_ATTR(sink_max_power, S_IRUGO | S_IWUSR,
		sink_max_power_show, sink_max_power_store);

static DEVICE_ATTR(src_current, S_IRUGO | S_IWUSR,
		src_current_show, src_current_store);
static DEVICE_ATTR(sink_current, S_IRUGO | S_IWUSR,
		snk_current_show, snk_current_store);

static DEVICE_ATTR(acc_support, S_IRUGO | S_IWUSR,
		acc_support_show, acc_support_store);
static DEVICE_ATTR(src_pref, S_IRUGO | S_IWUSR,
		src_pref_show, src_pref_store);
static DEVICE_ATTR(sink_pref, S_IRUGO | S_IWUSR,
		snk_pref_show, snk_pref_store);
static DEVICE_ATTR(pdo_set, S_IRUGO | S_IWUSR,
		NULL, pdo_set_store);

static struct attribute *aw35615_sysfs_attrs[] = {
	&dev_attr_reg.attr,
	&dev_attr_reinitialize.attr,
#ifdef AW_DEBUG
	&dev_attr_hostcom.attr,
#endif /* AW_DEBUG */
	&dev_attr_typec_state.attr,
	&dev_attr_port_type.attr,
	&dev_attr_cc_term.attr,
	&dev_attr_vconn_term.attr,
	&dev_attr_cc_pin.attr,
	&dev_attr_pe_state.attr,
	&dev_attr_pe_enabled.attr,
	&dev_attr_pwr_role.attr,
	&dev_attr_data_role.attr,
	&dev_attr_pd_specrev.attr,
	&dev_attr_vconn_source.attr,
	&dev_attr_sink_op_power.attr,
	&dev_attr_sink_max_power.attr,
	&dev_attr_src_current.attr,
	&dev_attr_sink_current.attr,
	&dev_attr_acc_support.attr,
	&dev_attr_src_pref.attr,
	&dev_attr_sink_pref.attr,
	&dev_attr_pdo_set.attr,
	NULL
};

static struct attribute_group aw35615_sysfs_attr_grp = {
	.name = "control",
	.attrs = aw35615_sysfs_attrs,
};

void aw_Sysfs_Init(void)
{
	AW_S32 ret = 0;
	struct aw35615_chip* chip = aw35615_GetChip();
	if (chip == NULL)
	{
		pr_err("%s - Chip structure is null!\n", __func__);
		return;
	}

#ifdef AW_DEBUG
	HCom_Init(&chip->port, 1);
#endif /* AW_DEBUG */

	/* create attribute group for accessing the AW35615 */
	ret = sysfs_create_group(&chip->client->dev.kobj, &aw35615_sysfs_attr_grp);
	if (ret)
	{
		pr_err("AWINIC %s - Error creating sysfs attributes!\n", __func__);
	}
}

/*****************************************************************************/
/*****************************************************************************/
/************************        Driver Helpers         **********************/
/*****************************************************************************/
/*****************************************************************************/
void aw_InitializeCore(void)
{
	struct aw35615_chip* chip = aw35615_GetChip();

	if (!chip) {
		pr_err("AWINIC  %s - Error: Chip structure is NULL!\n", __func__);
		return;
	}

	core_initialize(&chip->port);
	AW_LOG(" Core is initialized!\n");
}

AW_BOOL aw_IsDeviceValid(void)
{
	AW_U8 val = 0;
	struct aw35615_chip* chip = aw35615_GetChip();

	if (!chip) {
		pr_err("AWINIC  %s - Error: Chip structure is NULL!\n", __func__);
		return AW_FALSE;
	}

	if (!aw_I2C_ReadData((AW_U8)0x01, &val)) {
		pr_err("AWINIC  %s - Error: Could not communicate with \
				device over I2C!\n", __func__);
		return AW_FALSE;
	}

	AW_LOG("Device check passed chip id = 0x%x\n", val);

	return AW_TRUE;
}

AW_BOOL aw_reset(void)
{
	AW_U8 val = 1;
	struct aw35615_chip* chip = aw35615_GetChip();
	if (!chip)
	{
		pr_err("AWINIC  %s - Error: Chip structure is NULL!\n", __func__);
		return AW_FALSE;
	}

	// Reset the AW35615 and including the I2C registers to their default value.
	if (aw_I2C_WriteData((AW_U8)0x0C, 1, &val) == AW_FALSE)
	{
		pr_err("AWINIC  %s - Error: Could not communicate with \
				device over I2C!\n", __func__);
		return AW_FALSE;
	}

	return AW_TRUE;
}

void aw_InitChipData(void)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	if (chip == NULL)
	{
		pr_err("%s - Chip structure is null!\n", __func__);
		return;
	}

#ifdef AW_DEBUG
	chip->dbgTimerTicks = 0;
	chip->dbgTimerRollovers = 0;
	chip->dbgSMTicks = 0;
	chip->dbgSMRollovers = 0;
#endif  // AW_DEBUG

	/* GPIO Defaults */
	chip->gpio_IntN = -1;

	/* DPM Setup - TODO - Not the best place for this. */
	chip->port.PortID = 0;
	DPM_Init(&chip->dpm);
	DPM_AddPort(chip->dpm, &chip->port);
	chip->port.dpm = chip->dpm;

	chip->gpio_IntN_irq = -1;

	/* I2C Configuration */
	// Number of times to retry I2C reads and writes
	chip->numRetriesI2C = RETRIES_I2C;

	/* Worker thread setup */
	INIT_WORK(&chip->sm_worker, work_function);

	chip->queued = AW_FALSE;

	chip->highpri_wq = alloc_workqueue("AWINIC WQ", WQ_HIGHPRI|WQ_UNBOUND, 1);

	if (chip->highpri_wq == NULL)
	{
		pr_err("%s - Unable to allocate new work queue!\n", __func__);
		return;
	}

	/* HRTimer Setup */
	hrtimer_init(&chip->sm_timer, CLOCK_MONOTONIC, HRTIMER_MODE_ABS);
	chip->sm_timer.function = aw_sm_timer_callback;
}


/*****************************************************************************/
/*****************************************************************************/
/**********************      IRQ/Threading Helpers       *********************/
/*****************************************************************************/
/*****************************************************************************/
AW_S32 aw_EnableInterrupts(void)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	AW_S32 ret = 0;

	if (!chip) {
		pr_err("AWINIC  %s - Error: Chip structure is NULL!\n", __func__);
		return -ENOMEM;
	}

	/* Set up IRQ for INT_N GPIO */
	ret = gpio_to_irq(chip->gpio_IntN);
	if (ret < 0) {
		dev_err(&chip->client->dev, "%s - Error: Unable to request IRQ for \
				INT_N GPIO! Error code: %d\n", __func__, ret);
		chip->gpio_IntN_irq = -1;
		aw_GPIO_Cleanup();
		return ret;
	}
	chip->gpio_IntN_irq = ret;
	AW_LOG(" Success: Requested INT_N IRQ: '%d'\n", chip->gpio_IntN_irq);

	/* Use NULL thread_fn as we will be queueing a work function in the handler.
	 * Trigger is active-low, don't handle concurrent interrupts.
	 * devm_* allocation/free handled by system
	 */
	ret = devm_request_threaded_irq(&chip->client->dev, chip->gpio_IntN_irq,
			_aw_isr_intn, NULL, IRQF_ONESHOT | IRQF_TRIGGER_FALLING,
			AW_DT_INTERRUPT_INTN, chip);
	if (ret) {
		dev_err(&chip->client->dev, "%s - Error: Unable to request threaded \
				IRQ for INT_N GPIO! Error code: %d\n", __func__, ret);
		aw_GPIO_Cleanup();
		return ret;
	}

	enable_irq_wake(chip->gpio_IntN_irq);

	return 0;
}

void aw_StartTimer(struct hrtimer *timer, AW_U32 time_us)
{
	ktime_t ktime;
	struct aw35615_chip *chip = aw35615_GetChip();
	if (!chip) {
		pr_err("AWINIC  %s - Chip structure is NULL!\n", __func__);
		return;
	}

	/* Set time in (seconds, nanoseconds) */
	ktime = ktime_set(0, time_us * 1000);
	hrtimer_start(timer, ktime, HRTIMER_MODE_REL);

	return;
}

void aw_StopTimer(struct hrtimer *timer)
{
	struct aw35615_chip *chip = aw35615_GetChip();
	if (!chip) {
		pr_err("AWINIC  %s - Chip structure is NULL!\n", __func__);
		return;
	}

	hrtimer_cancel(timer);

	return;
}

AW_U64 get_system_time_ms(void)
{
	struct timeval time;

	do_gettimeofday(&time);
	return (time.tv_sec * 1000 +  time.tv_usec / 1000);
}

/*******************************************************************************
 * Function:        _aw_isr_intn
 * Input:           irq - IRQ that was triggered
 *                  dev_id - Ptr to driver data structure
 * Return:          irqreturn_t - IRQ_HANDLED on success, IRQ_NONE on failure
 * Description:     Activates the core
 ********************************************************************************/
static irqreturn_t _aw_isr_intn(AW_S32 irq, void *dev_id)
{
	struct aw35615_chip* chip = dev_id;
	if (!chip)
	{
		pr_err("AWINIC  %s - Error: Chip structure is NULL!\n", __func__);
		return IRQ_NONE;
	}

	aw_StopTimer(&chip->sm_timer);

	/* Schedule the process to handle the state machine processing */
	if (!chip->queued)
	{
		chip->queued = AW_TRUE;
		queue_work(chip->highpri_wq, &chip->sm_worker);
	}

	return IRQ_HANDLED;
}

static enum hrtimer_restart aw_sm_timer_callback(struct hrtimer *timer)
{
	struct aw35615_chip* chip =
		container_of(timer, struct aw35615_chip, sm_timer);

	if (!chip)
	{
		pr_err("AWINIC  %s - Chip structure is NULL!\n", __func__);
		return HRTIMER_NORESTART;
	}

	/* Schedule the process to handle the state machine processing */
	if (!chip->queued)
	{
		chip->queued = AW_TRUE;
		queue_work(chip->highpri_wq, &chip->sm_worker);
	}

	return HRTIMER_NORESTART;
}

AW_BOOL aw_set_pdo(AW_U16 pdo_num, AW_U16 pdo_cur)
{
	struct aw35615_chip* chip = aw35615_GetChip();

	if (!chip) {
		AW_LOG("AWINIC  %s - Chip structure is NULL!\n", __func__);
		return AW_FALSE;
	}

	AW_LOG("Received.NumDataObjects = %d\n",
			chip->port.SrcCapsHeaderReceived.NumDataObjects);

	if((chip->port.SrcCapsReceived[pdo_num - 1].PDO.SupplyType == pdoTypeAugmented) ||
			(pdo_num > chip->port.SrcCapsHeaderReceived.NumDataObjects) ||
			(pdo_num == 0)) {
		AW_LOG("The selected pdo is not supported\n");
		return AW_FALSE;
	}

	chip->port.USBPDTxFlag = AW_TRUE;
	chip->port.PDTransmitHeader.word = 0;
	chip->port.PDTransmitHeader.MessageType = DMTRequest;
	chip->port.PDTransmitHeader.NumDataObjects = 1;

	chip->port.PDTransmitObjects[0].object = 0;
	chip->port.PDTransmitObjects[0].FVRDO.ObjectPosition = pdo_num;
	chip->port.PDTransmitObjects[0].FVRDO.GiveBack =
			chip->port.PortConfig.SinkGotoMinCompatible;
	chip->port.PDTransmitObjects[0].FVRDO.CapabilityMismatch = AW_FALSE;
	chip->port.PDTransmitObjects[0].FVRDO.USBCommCapable =
			chip->port.PortConfig.SinkUSBCommCapable;
	chip->port.PDTransmitObjects[0].FVRDO.NoUSBSuspend =
			chip->port.PortConfig.SinkUSBSuspendOperation;
	chip->port.PDTransmitObjects[0].FVRDO.UnChnkExtMsgSupport = AW_FALSE;
	chip->port.PDTransmitObjects[0].FVRDO.OpCurrent = pdo_cur / 10;
	chip->port.PDTransmitObjects[0].FVRDO.MinMaxCurrent =
			chip->port.SrcCapsReceived[pdo_num - 1].FPDOSupply.MaxCurrent;

	if (!chip->queued) {
		chip->queued = AW_TRUE;
		queue_work(chip->highpri_wq, &chip->sm_worker);
	}

	return AW_TRUE;
}

AW_BOOL aw_set_apdo(AW_U16 apdo_vol, AW_U16 apdo_cur)
{
	struct aw35615_chip* chip = aw35615_GetChip();
	AW_U8 i = 0;
	AW_U8 apdo_num = 0;

	if (!chip) {
		AW_LOG("AWINIC  %s - Chip structure is NULL!\n", __func__);
		return AW_FALSE;
	}

	AW_LOG("Received.NumDataObjects = %d\n",
			chip->port.SrcCapsHeaderReceived.NumDataObjects);

	for(i = chip->port.SrcCapsHeaderReceived.NumDataObjects; i > 0; i--) {
		if (chip->port.SrcCapsReceived[i - 1].PDO.SupplyType ==
				pdoTypeAugmented) {
			apdo_num = i;
			break;
		}

		if (i == 1) {
			AW_LOG("The source does not support the PPS function\n");
			return AW_FALSE;
		}
	}

	chip->port.USBPDTxFlag = AW_TRUE;
	chip->port.PDTransmitHeader.word = 0;
	chip->port.PDTransmitHeader.MessageType = DMTRequest;
	chip->port.PDTransmitHeader.NumDataObjects = 1;

	chip->port.PDTransmitObjects[0].object = 0;
	chip->port.PDTransmitObjects[0].PPSRDO.ObjectPosition = apdo_num;
	chip->port.PDTransmitObjects[0].PPSRDO.CapabilityMismatch = AW_FALSE;
	chip->port.PDTransmitObjects[0].PPSRDO.USBCommCapable =
			chip->port.PortConfig.SinkUSBCommCapable;
	chip->port.PDTransmitObjects[0].PPSRDO.NoUSBSuspend =
			chip->port.PortConfig.SinkUSBSuspendOperation;
	chip->port.PDTransmitObjects[0].PPSRDO.UnChnkExtMsgSupport = AW_FALSE;
	chip->port.PDTransmitObjects[0].PPSRDO.Voltage = apdo_vol / 20;
	chip->port.PDTransmitObjects[0].PPSRDO.OpCurrent = apdo_cur / 50;

	if (!chip->queued) {
		chip->queued = AW_TRUE;
		queue_work(chip->highpri_wq, &chip->sm_worker);
	}

	return AW_TRUE;
}

static void work_function(struct work_struct *work)
{
	AW_U32 timeout = 0;

	struct aw35615_chip* chip =
		container_of(work, struct aw35615_chip, sm_worker);

	if (!chip)
	{
		pr_err("AWINIC  %s - Chip structure is NULL!\n", __func__);
		return;
	}

	/* Disable timer while processing */
	aw_StopTimer(&chip->sm_timer);

#ifdef AW_KERNEL_VER_OVER_4_19_1
	__pm_stay_awake(chip->aw35615_wakelock);
#else
	wake_lock(&chip->aw35615_wakelock);
#endif

	down(&chip->suspend_lock);

#ifdef AW_DEBUG
	/* Toggle debug GPIO when SM is called to measure thread tick rate */
	dbg_aw_GPIO_Set_SM_Toggle(AW_TRUE);
#endif /* AW_DEBUG */

	/* Run the state machine */
	core_state_machine(&chip->port);

#ifdef AW_DEBUG
	/* Toggle debug GPIO when SM is called to measure thread tick rate */
	dbg_aw_GPIO_Set_SM_Toggle(AW_FALSE);
#endif /* AW_DEBUG */

	/* Double check the interrupt line before exiting */
	if (platform_get_device_irq_state(chip->port.PortID))
	{
		queue_work(chip->highpri_wq, &chip->sm_worker);
	}
	else
	{
		chip->queued = AW_FALSE;

		/* Scan through the timers to see if we need a timer callback */
		timeout = core_get_next_timeout(&chip->port);

		if (timeout > 0)
		{
			if (timeout == 1)
			{
				/* A value of 1 indicates that a timer has expired
				 * or is about to expire and needs further processing.
				 */
				queue_work(chip->highpri_wq, &chip->sm_worker);
			}
			else
			{
				/* A non-zero time requires a future timer interrupt */
				aw_StartTimer(&chip->sm_timer, timeout);
			}
		}
	}

	up(&chip->suspend_lock);
#ifdef AW_KERNEL_VER_OVER_4_19_1
	__pm_relax(chip->aw35615_wakelock);
#else
	wake_unlock(&chip->aw35615_wakelock);
#endif
}

void stop_usb_host(struct aw35615_chip* chip)
{
	AW_LOG("aw35615 - typec_attach_old= %d\n", chip->tcpc->typec_attach_old);

	chip->tcpc->typec_attach_new = TYPEC_UNATTACHED;
	tcpci_notify_typec_state(chip->tcpc);
	if (chip->tcpc->typec_attach_old == TYPEC_ATTACHED_SRC) {
		tcpci_source_vbus(chip->tcpc,
			TCP_VBUS_CTRL_TYPEC, TCPC_VBUS_SOURCE_0V, 0);
		chip->is_vbus_present = AW_FALSE;
	}
	chip->tcpc->typec_attach_old = TYPEC_UNATTACHED;
}
void start_usb_host(struct aw35615_chip* chip, bool ss)
{
	AW_LOG("aw35615 - ss=%d\n", ss);
	chip->tcpc_desc->rp_lvl = TYPEC_CC_RP_1_5;
	if (chip->tcpc->typec_attach_new != TYPEC_ATTACHED_SRC) {
		chip->tcpc->typec_attach_new = TYPEC_ATTACHED_SRC;
		tcpci_source_vbus(chip->tcpc,
			TCP_VBUS_CTRL_TYPEC, TCPC_VBUS_SOURCE_5V, 1500);
		chip->is_vbus_present = AW_TRUE;
		tcpci_notify_typec_state(chip->tcpc);
		chip->tcpc->typec_attach_old = TYPEC_ATTACHED_SRC;
	}
}
void stop_usb_peripheral(struct aw35615_chip* chip)
{
	AW_LOG("aw35615 - typec_attach_old= %d\n", chip->tcpc->typec_attach_old);

	chip->tcpc->typec_attach_new = TYPEC_UNATTACHED;
	tcpci_notify_typec_state(chip->tcpc);
	if (chip->tcpc->typec_attach_old == TYPEC_ATTACHED_SRC) {
		tcpci_source_vbus(chip->tcpc,
			TCP_VBUS_CTRL_TYPEC, TCPC_VBUS_SOURCE_0V, 0);
	}
	chip->tcpc->typec_attach_old = TYPEC_UNATTACHED;
}
void start_usb_peripheral(struct aw35615_chip* chip)
{
	if (chip->tcpc->typec_attach_new != TYPEC_ATTACHED_SNK) {
		chip->tcpc->typec_attach_new = TYPEC_ATTACHED_SNK;
		tcpci_notify_typec_state(chip->tcpc);
		chip->tcpc->typec_attach_old = TYPEC_ATTACHED_SNK;
	}
}

void handle_core_event(AW_U32 event, AW_U8 portId,
		void *usr_ctx, void *app_ctx)
{
	static int usb_state = 0;
	static bool start_power_swap = AW_FALSE;
	AW_U32 set_voltage;
	AW_U32 op_current;
	int type;
	struct aw35615_chip* chip = aw35615_GetChip();

	if (!chip) {
		AW_LOG("aw35615 - Error: Chip structure is NULL!\n");
		return;
	}

	switch (event) {
	case CC1_ORIENT:
	case CC2_ORIENT:
		AW_LOG("aw35615 :CC Changed=0x%x\n", event);

		if (event == CC1_ORIENT)
			chip->tcpc->typec_polarity = false;
		else
			chip->tcpc->typec_polarity = true;

		if (chip->port.sourceOrSink == SINK) {
			start_usb_peripheral(chip);
			usb_state = 1;
			AW_LOG("aw35615 start_usb_peripheral\n");
		} else if (chip->port.sourceOrSink == SOURCE) {
			start_usb_host(chip, true);
			usb_state = 2;
			AW_LOG("aw35615 start_usb_host\n");
		}

		break;
	case CC_NO_ORIENT:
		AW_LOG("aw35615 CC_NO_ORIENT=0x%x\n", event);
		start_power_swap = false;
		if (usb_state == 1) {
			stop_usb_peripheral(chip);
			usb_state = 0;
			AW_LOG("aw35615 - stop_usb_peripheral,event=0x%x,usb_state=%d\n",
					event, usb_state);
		} else if (usb_state == 2) {
			stop_usb_host(chip);
			usb_state = 0;
			AW_LOG("aw35615 - stop_usb_host,event=0x%x,usb_state=%d\n",
					event, usb_state);
		}
        
		//dual_role_instance_changed(chip->dual_role);
		break;
	case PD_STATE_CHANGED:
		AW_LOG("aw35615 :PD_STATE_CHANGED=0x%x, PE_ST=%d\n",
				event, chip->port.PolicyState);

		if (chip->port.PolicyState == peSinkReady &&
			chip->port.PolicyHasContract == AW_TRUE) {
			AW_LOG("aw35615 update power_supply properties\n");

			AW_LOG("aw35615 req_obj=0x%x, sel_src_caps=0x%x\n",
					chip->port.USBPDContract.object,
				chip->port.SrcCapsReceived[
				chip->port.USBPDContract.FVRDO.ObjectPosition - 1].object);

			set_voltage =
				chip->port.SrcCapsReceived[chip->port.USBPDContract.FVRDO.ObjectPosition - 1].FPDOSupply.Voltage;
			op_current = chip->port.USBPDContract.FVRDO.OpCurrent;

			AW_LOG("aw35615 set_voltage=%d, op_current=%d\n",
					set_voltage, op_current);

		}
		break;
	case PD_NO_CONTRACT:
		AW_LOG("aw35615 :PD_NO_CONTRACT=0x%x, PE_ST=%d\n",
				event, chip->port.PolicyState);

		break;
	case PD_NEW_CONTRACT:
		AW_LOG("aw35615 :PD_NEW_CONTRACT=0x%x, PE_ST=%d\n",
				event, chip->port.PolicyState);

		tcpci_sink_vbus(chip->tcpc,
				TCP_VBUS_CTRL_TYPEC, TCPC_VBUS_SOURCE_5V, 3000);
		break;
	case DATA_ROLE:
		AW_LOG("aw35615 :DATA_ROLE=0x%x\n", event);

		if (chip->port.PolicyIsDFP == AW_FALSE) {
			if (usb_state == 2)
				stop_usb_host(chip);
			start_usb_peripheral(chip);
			usb_state = 1;
		} else if (chip->port.PolicyIsDFP == AW_TRUE) {
			if (usb_state == 1)
				stop_usb_peripheral(chip);
			start_usb_host(chip, true);
			usb_state = 2;

			/* ensure host is started before allowing DP */

		}

		 //dual_role_instance_changed(chip->dual_role);
		break;
	case POWER_ROLE:
		AW_LOG("aw35615 - POWER_ROLE event=0x%x", event);
		AW_LOG("aw35615 - POWER_ROLE start_power_swap=%d", start_power_swap);

		if (start_power_swap == AW_FALSE) {
			start_power_swap = true;
			type=1;
			//control_charger_type(type,1);

		} else {
			start_power_swap = false;
			type=0;//CHARGER_UNKNOWN;
			//control_charger_type(type,0);
		}

		break;
	default:
		AW_LOG("aw35615 - default=0x%x", event);
		break;
	}
}

void aw35615_init_event_handler(void)
{
	/* max observer is 10 */
	register_observer(CC_ORIENT_ALL|PD_CONTRACT_ALL|POWER_ROLE|
			PD_STATE_CHANGED|DATA_ROLE|AUDIO_ACC|CUSTOM_SRC|
			EVENT_ALL,
			handle_core_event, NULL);
}
