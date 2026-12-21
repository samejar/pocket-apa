#pragma once
#include "pocket_provider.h"

static void pocket_register_commands(cJSON *commands);
#define PRODUCT_CONTROL_REGISTER_COMMANDS pocket_register_commands
