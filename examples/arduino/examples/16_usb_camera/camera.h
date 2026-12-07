#pragma once
#include <stdint.h>
#include "esp_err.h"
#ifdef __cplusplus
extern "C" {
#endif
/** Start the USB, UVC and decoder tasks, or return the initialization error. */
esp_err_t startCamera(void);
/** Center a decoded RGB565 image on the LCD and report the frame switch result. */
esp_err_t showCameraFrame(const uint16_t *pixels, unsigned width, unsigned height);
/** Clear the preview after a camera disconnect. */
void clearCameraScreen(void);
#ifdef __cplusplus
}
#endif
