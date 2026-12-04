#ifndef SRC_PROTOCOL_PROTOCOL_CONST
#define SRC_PROTOCOL_PROTOCOL_CONST

#include <cstdint>

// Known Carlinkit product ids (vendor 0x1314). Used to find the dongle when
// "product-id" is not set. Add new ids here if another revision appears.
static const uint16_t CARLINKIT_PIDS[] = {0x1520, 0x1521};

#define PROTOCOL_STATUS_UNKNOWN -1     // Manual > 0
#define PROTOCOL_STATUS_INITIALISING 0 // Initialised > 1
#define PROTOCOL_STATUS_NO_DEVICE 1    // Start linking > 3
#define PROTOCOL_STATUS_LINKING 2      // Linked > 4, Failed in sequence > 3
#define PROTOCOL_STATUS_ERROR 3        // Linked > 4, no device in sequence > 1
#define PROTOCOL_STATUS_ONLINE 4       // Phone connected > 5, no device > 1
#define PROTOCOL_STATUS_CONNECTED 5    // Phone disconnected > 4, no device > 1

#define MAGIC 0x55aa55aa
#define MAGIC_ENC 0x55bb55bb

#define CMD_OPEN 1
#define CMD_PLUGGED 2
#define CMD_STATE 3
#define CMD_UNPLUGGED 4
#define CMD_TOUCH 5
#define CMD_VIDEO_DATA 6
#define CMD_AUDIO_DATA 7
#define CMD_CONTROL 8
#define CMD_UNKNOWN_9 9
#define CMD_APP_INFO 10
#define CMD_BLUETOOTH_INFO 13
#define CMD_WIFI_INFO 14
#define CMD_DISCONNECT_PHONE 15 // Host > dongle, no payload: drop the current phone
#define CMD_CONNECT_DEVICE 17    // Host > dongle, 17-byte ASCII Bluetooth address: connect that phone
#define CMD_DEVICE_LIST 18       // Both ways: paired list, "<address><name>\n" per phone, ends with \0
#define CMD_DEVICE_ONLINE 19     // Dongle > host: comma-separated addresses of paired phones in range
#define CMD_MULTI_TOUCH 23
#define CMD_JSON_CONTROL 25
#define CMD_MANUFACTURER 20
#define CMD_UNKNOWN_38 38
#define CMD_MEDIA_INFO 42
#define CMD_SEND_FILE 153
#define CMD_UNKNOWN_136 136
#define CMD_DAYNIGHT 162
#define CMD_HEARTBEAT 170
#define CMD_VERSION 204
#define CMD_ENCRYPTION 240

// Control values (CMD_CONTROL) used for phone management. Host > dongle unless noted.
#define CTRL_AUTOCONNECT 1001      // Dongle-side autoconnect
#define CTRL_START_CONNECT 1002    // Start connecting to a phone
#define CTRL_SCANNING 1003         // Dongle > host
#define CTRL_DEVICE_FOUND 1004     // Dongle > host
#define CTRL_DEVICE_NOT_FOUND 1005 // Dongle > host
#define CTRL_CONNECT_FAILED 1006   // Dongle > host
#define CTRL_BT_CONNECTED 1007     // Dongle > host
#define CTRL_BT_DISCONNECTED 1008  // Dongle > host
#define CTRL_WIFI_CONNECTED 1009   // Dongle > host
#define CTRL_WIFI_DISCONNECTED 1010 // Dongle > host
#define CTRL_BT_PAIR_START 1011    // Bluetooth pairing mode
#define CTRL_WIFI_PAIR 1012
#define CTRL_GET_ONLINE_LIST 1013  // Ask for the in-range list, answered with CMD_DEVICE_ONLINE

#define BTN_SIRI 5
#define BTN_MICROPHONE 7
#define BTN_SCREEN_REFRESH 12
// Navigation buttons
#define BTN_LEFT 100
#define BTN_RIGHT 101
#define BTN_SELECT_DOWN 104
#define BTN_SELECT_UP 105
#define BTN_BACK 106
#define BTN_DOWN 114
#define BTN_HOME 200
// Play control buttons
#define BTN_PLAY 201
#define BTN_PAUSE 202
#define BTN_203 203 // pause/resume??
#define BTN_NEXT_TRACK 204
#define BTN_PREVIOUS_TRACK 205
// Unknown buttons, volume????
#define BTN_300 300
#define BTN_301 301

#define AUDIO_BUFFER_SIZE 2560
#define AUDIO_BUFFER_OFFSET 12

#define OFFSET_AUDIO_FORMAT 0

struct ProtocolCmdEntry
{
    int cmd;
    const char *name;
};

const ProtocolCmdEntry protocolCmdList[] = {
    {CMD_OPEN, "Open"},
    {CMD_PLUGGED, "Plugged"},
    {CMD_STATE, "State"},
    {CMD_UNPLUGGED, "Unplugged"},
    {CMD_TOUCH, "Touch"},
    {CMD_VIDEO_DATA, "Video"},
    {CMD_AUDIO_DATA, "Audio"},
    {CMD_CONTROL, "Control Bin"},
    {CMD_APP_INFO, "AppInfo"},
    {CMD_BLUETOOTH_INFO, "Bluetooth Info"},
    {CMD_WIFI_INFO, "WiFi Info"},
    {CMD_DISCONNECT_PHONE, "Disconnect"},
    {CMD_CONNECT_DEVICE, "Connect Device"},
    {CMD_DEVICE_LIST, "Device List"},
    {CMD_DEVICE_ONLINE, "Devices Online"},
    {CMD_MULTI_TOUCH, "Multi Touch"},
    {CMD_JSON_CONTROL, "Control JSON"},
    {CMD_MANUFACTURER, "Manufacturer"},
    {CMD_MEDIA_INFO, "Media info"},
    {CMD_SEND_FILE, "File"},
    {CMD_DAYNIGHT, "DeyNight Mode"},
    {CMD_HEARTBEAT, "Heartbeat"},
    {CMD_VERSION, "Version"},
    {CMD_ENCRYPTION, "Encryption"}};


#endif /* SRC_PROTOCOL_PROTOCOL_CONST */
