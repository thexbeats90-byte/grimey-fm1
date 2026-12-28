/* SPDX-License-Identifier: MPL-2.0 */
/* grimey-fm1: the app's half of the contract with fm1-base's platform (after fm1-base's template). */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "GRIMEY"
#define APP_SPLASH_RGB RGB(150, 30, 24)
#define APP_SPLASH                       /* app_splash draws the start */
void app_splash(void);
#define APP_BLOCK 256u
#define APP_TOUCH                        /* velocity from the keys */

enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u}

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
