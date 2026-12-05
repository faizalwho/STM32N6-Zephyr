# STM32N6-Zephyr

Live camera preview on the ST [STM32N6570-DK](https://www.st.com/en/evaluation-tools/stm32n6570-dk.html)
Discovery kit, built on [Zephyr RTOS](https://www.zephyrproject.org/). Frames
from the camera module are shown on the board's LCD using LVGL, with an
on-screen FPS and CPU load monitor.

## Hardware

- STM32N6570-DK (STM32N657, Arm Cortex-M55) with its 5" LCD
- ST B-CAMS-IMX (MB1854) camera module with a Sony IMX335 sensor
- USB cable to the ST-LINK port, for power, flashing and the serial console

## How it works

```
IMX335 --CSI-2--> DCMIPP (ISP, crop, scale) --> RGB565 buffers --> LVGL --> LCD
1296x972 raw                                    800x480, in PSRAM
```

1. The sensor outputs raw Bayer frames over two CSI-2 data lanes, in its 2x2
   binned mode (1296x972).
2. The DCMIPP peripheral corrects the image, crops it to 1296x778 (the aspect
   ratio of the LCD), scales it to 800x480 and converts it to RGB565.
3. Two frame buffers in external PSRAM cycle between the camera driver and the
   application.
4. For each frame, the application points an LVGL image at the buffer (the
   application does not copy the frame), runs the LVGL timer handler, then
   returns the buffer to the driver.

### Frame rate

The application requests 60 fps after starting the stream, because the sensor
only enters its binned mode, needed for rates above 30 fps, at that point. To
match:

- The LCD pixel clock is set to 25 MHz, for a refresh rate of about 61 Hz.
- The LVGL redraw period is 10 ms, below the 16.7 ms camera frame time.
- The NemaGFX and DMA2D accelerators are enabled in LVGL.

### Image quality

[src/isp.c](src/isp.c) configures the DCMIPP image signal processor through the
driver's `stm32_dcmipp_isp_init()` hook:

- Black level subtraction
- White balance gains for red and blue
- Color correction matrix with a saturation boost of about 1.6x
- Gamma correction

[src/main.c](src/main.c) also sets the sensor's analog gain to 26 dB and writes
its horizontal reverse register so that the preview is not mirrored.

All of these values are fixed. There is no auto exposure or auto white balance,
so brightness and color vary with the lighting. Adjust the values in those two
files to suit your scene.

### Camera power-up

The camera module is powered by a GPIO hog during boot, and the sensor needs
some time before it answers on I2C.
[src/camera_power_delay.c](src/camera_power_delay.c) adds a 100 ms delay that
runs before the video drivers initialize.

## Project layout

| Path | Contents |
| --- | --- |
| [src/main.c](src/main.c) | Video format and sensor setup, capture/display loop |
| [src/isp.c](src/isp.c) | Image correction in the DCMIPP ISP |
| [src/camera_power_delay.c](src/camera_power_delay.c) | Boot delay for camera power-up |
| [CMakeLists.txt](CMakeLists.txt) | Build setup, selects the camera shield |
| [Kconfig](Kconfig) | Application options for video size, crop and flip |
| [prj.conf](prj.conf) | Common configuration: logging, video, display, LVGL, performance monitor |
| [boards/stm32n6570_dk.conf](boards/stm32n6570_dk.conf) | Sensor mode, resolution, crop, redraw period and buffer heap size |
| [boards/stm32n6570_dk.overlay](boards/stm32n6570_dk.overlay) | LCD pixel clock |

## Prerequisites

- A Zephyr development environment, set up as described in the
  [Getting Started Guide](https://docs.zephyrproject.org/latest/develop/getting_started/index.html).
  The project has been developed against Zephyr `main` shortly after v4.5.0-rc3
  (commit `5c71a733110`).
- [STM32CubeProgrammer](https://www.st.com/en/development-tools/stm32cubeprog.html)
  2.18.0 or later, with `STM32_SigningTool_CLI` available in `PATH`.

## Build

Clone this repository into your west workspace, next to the `zephyr` directory:

```bash
cd zephyrproject
git clone https://github.com/faizalwho/STM32N6-Zephyr.git stm32n6_zephyr
```

Then build from the workspace directory:

```bash
west build -p always -b stm32n6570_dk --sysbuild stm32n6_zephyr
```

`--sysbuild` is required: it also builds the MCUboot bootloader that loads the
application. The application executes in place (XIP) from external flash.

The camera shield is set in `CMakeLists.txt`, so there is no need to pass
`--shield`.

## Flash and run

1. With the board unpowered, set the boot switches to **BOOT0 = 0,
   BOOT1 = 1**, then connect it.
2. Flash:

   ```bash
   west flash
   ```

3. Set the boot switches to **BOOT0 = 0, BOOT1 = 0**.
4. Power cycle the board.

The camera image appears on the LCD. Log messages, including the camera's
supported formats, the selected format and the frame rate, are printed on the
ST-LINK virtual COM port at 115200 8N1.

## Configuration

Application options are defined in [Kconfig](Kconfig). The values for this
board are in [boards/stm32n6570_dk.conf](boards/stm32n6570_dk.conf).

| Option | Default | This board | Description |
| --- | --- | --- | --- |
| `CONFIG_VIDEO_WIDTH` | 320 | 800 | Output frame width |
| `CONFIG_VIDEO_HEIGHT` | 240 | 480 | Output frame height |
| `CONFIG_VIDEO_SOURCE_CROP_LEFT` | 0 | 0 | Crop area left edge |
| `CONFIG_VIDEO_SOURCE_CROP_TOP` | 0 | 97 | Crop area top edge |
| `CONFIG_VIDEO_SOURCE_CROP_WIDTH` | 0 | 1296 | Crop area width, 0 disables cropping |
| `CONFIG_VIDEO_SOURCE_CROP_HEIGHT` | 0 | 778 | Crop area height, 0 disables cropping |
| `CONFIG_VIDEO_HFLIP` | n | n | Horizontal flip, see below |
| `CONFIG_VIDEO_VFLIP` | n | n | Vertical flip, see below |

The crop area is given in sensor frame coordinates. The sensor frame size is set
by the Zephyr options `CONFIG_VIDEO_STM32_DCMIPP_SENSOR_WIDTH` and
`CONFIG_VIDEO_STM32_DCMIPP_SENSOR_HEIGHT` (1296 and 972 here).

The IMX335 driver does not provide flip controls, so `CONFIG_VIDEO_HFLIP` and
`CONFIG_VIDEO_VFLIP` have no effect with this camera.

`CONFIG_VIDEO_BUFFER_POOL_HEAP_SIZE` (1600000 here) must be large enough for both
frame buffers (width x height x 2 bytes each). Increase it if you raise the
resolution or the number of buffers.

## Troubleshooting

- **The sensor does not respond at boot:** check that the camera module is
  firmly connected. The delay in `src/camera_power_delay.c` must stay ahead of
  `CONFIG_VIDEO_INIT_PRIORITY`.
- **"Unable to alloc video buffer":** increase
  `CONFIG_VIDEO_BUFFER_POOL_HEAP_SIZE`.
- **The image is too dark, too bright or has a color cast:** the gain and color
  settings are fixed. See [Image quality](#image-quality).
- **The new firmware does not start after flashing:** check that both boot
  switches are at 0 and power cycle the board.
