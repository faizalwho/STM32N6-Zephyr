/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/init.h>
#include <zephyr/kernel.h>

/*
 * The camera module is powered by a GPIO hog shortly before the video drivers
 * start. Wait here so that the sensor answers on I2C when its driver runs.
 */
static int camera_power_delay(void)
{
	k_msleep(100);

	return 0;
}

/* After the GPIO hogs and I2C, before CONFIG_VIDEO_INIT_PRIORITY (60) */
SYS_INIT(camera_power_delay, POST_KERNEL, 55);
