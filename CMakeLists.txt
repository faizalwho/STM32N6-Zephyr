# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.28.0)

# ST B-CAMS-IMX (MB1854) camera module
set(SHIELD st_b_cams_imx_mb1854)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(stm32n6_zephyr)

target_sources(app PRIVATE src/main.c src/camera_power_delay.c src/isp.c)
