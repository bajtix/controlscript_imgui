// How many threads are possible at once
#define CS_EXECUTORS_COUNT 16
// How long the identifiers are
#define CS_NAME_LEN 32
// File version
#define CS_LANG_VERSION 1

// Editor strings
#define CS_DEFAULT_SIDEBAR_SIZE 250
#define CS_TEXT_DELETE "Delete"
#define CS_TEXT_BLOCKS "Blocks"
#define CS_TEXT_VARIABLES "Variables"
#define CS_TEXT_MENU "Menu"
#define CS_TEXT_CONFIRM "Confirm"
#define CS_TEXT_CANCEL "Cancel"

// Block colors
#define CS_COLOR_LOOP 0xFF33AA33
#define CS_COLOR_CONDITIONAL 0xFFAA3333
#define CS_COLOR_INSTRUCTION 0xFF339E9E
#define CS_COLOR_SPECIAL_INSTRUCTION 0xFF222299
#define CS_COLOR_EVENT_HANDLER 0xFF9A4477

// Unused
#define CS_PRETTY_COLORS 0xFF00FF00, 0xFF0000FF, 0xFFFF0000

struct Application;
typedef struct Application CSData;
