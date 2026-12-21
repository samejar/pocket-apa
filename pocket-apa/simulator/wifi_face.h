// Muse's desktop build enables the BLE Gadget home by default. Render the
// Wi-Fi profile selected by the board firmware in the production UI source.
#include "muse_home_ui.h"
#undef MUSE_HOME_UI
#define MUSE_HOME_UI 0
#include "sdkconfig.h"
#undef CONFIG_MUSE_GADGET_BLE_LIVE_CALL
#define CONFIG_MUSE_GADGET_BLE_LIVE_CALL 0
