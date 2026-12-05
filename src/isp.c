/* SPDX-License-Identifier: Apache-2.0 */

/* Fixed black level, white balance, colour and gamma correction in the DCMIPP ISP */

#include <errno.h>

/* Must precede stm32_dcmipp.h, which uses the HAL types */
#include <stm32n6xx_hal.h>

#include <zephyr/device.h>
#include <zephyr/drivers/video/stm32_dcmipp.h>

/* Overrides the weak hook called by the DCMIPP driver during its init */
int stm32_dcmipp_isp_init(DCMIPP_HandleTypeDef *hdcmipp, const struct device *source)
{
	/* Channel gain = (multiplier / 128) * 2^shift */
	DCMIPP_ExposureConfTypeDef wb = {
		.MultiplierRed = 210,   /* about 1.64x */
		.MultiplierGreen = 128, /* 1.0x */
		.MultiplierBlue = 225,  /* about 1.76x */
	};

	/* Sensor output for black, subtracted from every channel */
	DCMIPP_BlackLevelConfTypeDef black = {
		.RedCompBlackLevel = 12,
		.GreenCompBlackLevel = 12,
		.BlueCompBlackLevel = 12,
	};
	/*
	 * Saturation boost of about 1.6x, with extra red removed from green so
	 * that reds do not turn orange. 256 is 1.0 and each row adds up to 256,
	 * so greys are unchanged.
	 */
	DCMIPP_ColorConversionConfTypeDef color = {
		.ClampOutputSamples = DISABLE,
		.OutputSamplesType = DCMIPP_CLAMP_RGB,
		.RR = 364, .RG = -90, .RB = -18,
		.GR = -90, .GG = 364, .GB = -18,
		.BR = -46, .BG = -90, .BB = 392,
	};

	ARG_UNUSED(source);

	if (HAL_DCMIPP_PIPE_SetISPBlackLevelCalibrationConfig(hdcmipp, DCMIPP_PIPE1,
							      &black) != HAL_OK ||
	    HAL_DCMIPP_PIPE_EnableISPBlackLevelCalibration(hdcmipp, DCMIPP_PIPE1) != HAL_OK ||
	    HAL_DCMIPP_PIPE_SetISPExposureConfig(hdcmipp, DCMIPP_PIPE1, &wb) != HAL_OK ||
	    HAL_DCMIPP_PIPE_EnableISPExposure(hdcmipp, DCMIPP_PIPE1) != HAL_OK ||
	    HAL_DCMIPP_PIPE_SetISPColorConversionConfig(hdcmipp, DCMIPP_PIPE1, &color) != HAL_OK ||
	    HAL_DCMIPP_PIPE_EnableISPColorConversion(hdcmipp, DCMIPP_PIPE1) != HAL_OK ||
	    HAL_DCMIPP_PIPE_EnableGammaConversion(hdcmipp, DCMIPP_PIPE1) != HAL_OK) {
		return -EIO;
	}

	return 0;
}
