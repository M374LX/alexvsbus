/*
 * Alex vs Bus
 * Copyright (C) 2021-2025 M374LX
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 */

/*
 * File:
 * defs.h
 *
 * Description:
 * Miscellaneous definitions for constants and structs
 *
 */

//------------------------------------------------------------------------------

#ifndef ALEXVSBUS_DEFS_H
#define ALEXVSBUS_DEFS_H

#include <stdbool.h>



//==========================================================================
// Fixed point definitions
//

//All fixed point variables and values used by the game are 16.16
#define FIXED_FRAC_BITS         16

#define FIXED_UNIT              (1 << FIXED_FRAC_BITS)

#define MAKE_FIXED(n)           ((n) * FIXED_UNIT)
#define FIXED_TO_INT(n)         ((n) >> FIXED_FRAC_BITS)

typedef int fixed;



//==========================================================================
// Constants: general
//

//Game title, release, and repository URL
#define GAME_TITLE              "Alex vs Bus: The Race"
#define RELEASE                 "2025.06.16.0"
#define REPOSITORY              "https://github.com/M374LX/alexvsbus"

#define STEPS_PER_SECOND        60

//Screen types
enum {
	SCR_NONE                    = 0,
	SCR_MENU                    = 1,
	SCR_FINALSCORE              = 2,
	SCR_PLAY                    = 3,
};

//Delayed action types
enum {
	DELACT_NONE                 = 0,
	DELACT_START_PLAY           = 1,
	DELACT_TRY_AGAIN            = 2,
	DELACT_NEXT_DIFFICULTY      = 3,
	DELACT_TITLE                = 4,
};

//Difficulty
enum {
	DIFFICULTY_NORMAL           = 0,
	DIFFICULTY_HARD             = 1,
	DIFFICULTY_SUPER            = 2,
	DIFFICULTY_MAX              = DIFFICULTY_SUPER,
};

//Level load errors
enum {
	LVLERR_NONE                 = 0,
	LVLERR_CANNOT_OPEN          = 1,
	LVLERR_TOO_LARGE            = 2,
	LVLERR_INVALID              = 3,
};

//Maximum supported size for the virtual screen
#define VSCREEN_MAX_WIDTH       480
#define VSCREEN_MAX_HEIGHT      270

//Minimum supported size for the virtual screen
#define VSCREEN_MIN_WIDTH       256
#define VSCREEN_MIN_HEIGHT      192

//Minimum size for the virtual screen when using automatic sizing (except
//if the screen is very small)
#define VSCREEN_AUTO_MIN_WIDTH  416
#define VSCREEN_AUTO_MIN_HEIGHT 240

//Screen wiping commands
enum {
	WIPECMD_NONE                = 0,
	WIPECMD_IN                  = 1,
	WIPECMD_OUT                 = 2,
	WIPECMD_CLEAR               = 3,
};

//Other screen wiping constants
#define WIPE_MAX_VALUE          (VSCREEN_MAX_HEIGHT / 2)
#define WIPE_DELTA              8

//Text colors
enum {
	TXTCOL_WHITE                = 0,
	TXTCOL_GREEN                = 1,
	TXTCOL_GRAY                 = 2,
};

//As in many retro games, 8x8 tiles are commonly used as the basic unit for
//positioning and size
#define TILE_SIZE               8



//==========================================================================
// Constants: values depending on the steps per second
//

//Time intervals (seconds)
#define SECS_002                (0.02f   * STEPS_PER_SECOND)
#define SECS_005                (0.05f   * STEPS_PER_SECOND)
#define SECS_01                 (0.1f    * STEPS_PER_SECOND)
#define SECS_02                 (0.2f    * STEPS_PER_SECOND)
#define SECS_05                 (0.5f    * STEPS_PER_SECOND)
#define SECS_07                 (0.7f    * STEPS_PER_SECOND)
#define SECS_1                  (1.0f    * STEPS_PER_SECOND)
#define SECS_2                  (2.0f    * STEPS_PER_SECOND)
#define SECS_3                  (3.0f    * STEPS_PER_SECOND)
#define SECS_4                  (4.0f    * STEPS_PER_SECOND)

//Velocities (pixels per second)
#define PXS_6                   MAKE_FIXED(6.0f    / STEPS_PER_SECOND)
#define PXS_12                  MAKE_FIXED(12.0f   / STEPS_PER_SECOND)
#define PXS_15                  MAKE_FIXED(15.0f   / STEPS_PER_SECOND)
#define PXS_24                  MAKE_FIXED(24.0f   / STEPS_PER_SECOND)
#define PXS_30                  MAKE_FIXED(30.0f   / STEPS_PER_SECOND)
#define PXS_60                  MAKE_FIXED(60.0f   / STEPS_PER_SECOND)
#define PXS_72                  MAKE_FIXED(72.0f   / STEPS_PER_SECOND)
#define PXS_84                  MAKE_FIXED(84.0f   / STEPS_PER_SECOND)
#define PXS_90                  MAKE_FIXED(90.0f   / STEPS_PER_SECOND)
#define PXS_102                 MAKE_FIXED(102.0f  / STEPS_PER_SECOND)
#define PXS_120                 MAKE_FIXED(120.0f  / STEPS_PER_SECOND)
#define PXS_126                 MAKE_FIXED(126.0f  / STEPS_PER_SECOND)
#define PXS_132                 MAKE_FIXED(132.0f  / STEPS_PER_SECOND)
#define PXS_144                 MAKE_FIXED(144.0f  / STEPS_PER_SECOND)
#define PXS_150                 MAKE_FIXED(150.0f  / STEPS_PER_SECOND)
#define PXS_156                 MAKE_FIXED(156.0f  / STEPS_PER_SECOND)
#define PXS_162                 MAKE_FIXED(162.0f  / STEPS_PER_SECOND)
#define PXS_180                 MAKE_FIXED(180.0f  / STEPS_PER_SECOND)
#define PXS_192                 MAKE_FIXED(192.0f  / STEPS_PER_SECOND)
#define PXS_204                 MAKE_FIXED(204.0f  / STEPS_PER_SECOND)
#define PXS_210                 MAKE_FIXED(210.0f  / STEPS_PER_SECOND)
#define PXS_246                 MAKE_FIXED(246.0f  / STEPS_PER_SECOND)
#define PXS_252                 MAKE_FIXED(252.0f  / STEPS_PER_SECOND)
#define PXS_258                 MAKE_FIXED(258.0f  / STEPS_PER_SECOND)
#define PXS_300                 MAKE_FIXED(300.0f  / STEPS_PER_SECOND)
#define PXS_360                 MAKE_FIXED(360.0f  / STEPS_PER_SECOND)
#define PXS_408                 MAKE_FIXED(408.0f  / STEPS_PER_SECOND)
#define PXS_510                 MAKE_FIXED(510.0f  / STEPS_PER_SECOND)
#define PXS_720                 MAKE_FIXED(720.0f  / STEPS_PER_SECOND)
#define PXS_1200                MAKE_FIXED(1200.0f / STEPS_PER_SECOND)

//Used for accelerations
#define STEPS_PER_SECOND_SQUARED (STEPS_PER_SECOND * STEPS_PER_SECOND)

//Accelerations (pixels per second squared)
#define PXSS_198                MAKE_FIXED(198.0f / STEPS_PER_SECOND_SQUARED)
#define PXSS_216                MAKE_FIXED(216.0f / STEPS_PER_SECOND_SQUARED)
#define PXSS_234                MAKE_FIXED(234.0f / STEPS_PER_SECOND_SQUARED)
#define PXSS_252                MAKE_FIXED(252.0f / STEPS_PER_SECOND_SQUARED)
#define PXSS_504                MAKE_FIXED(504.0f / STEPS_PER_SECOND_SQUARED)



//==========================================================================
// Constants: input
//

//Player input actions (bitfield)
enum {
	INPUT_UP                    = (1 << 0),
	INPUT_DOWN                  = (1 << 1),
	INPUT_LEFT                  = (1 << 2),
	INPUT_RIGHT                 = (1 << 3),
	INPUT_JUMP                  = (1 << 4),
	INPUT_PAUSE                 = (1 << 5),
	INPUT_PAUSE_TOUCH           = (1 << 6),
	INPUT_MENU_CONFIRM          = (1 << 7),
	INPUT_MENU_RETURN           = (1 << 8),
	INPUT_CFG_AUDIO_TOGGLE      = (1 << 9),
};

#define MAX_GAMEPADS            8

#define MAX_TOUCH_POINTS        10

//Touchscreen button positions
#define TOUCH_LEFT_X            0
#define TOUCH_LEFT_OFFSET_Y     72
#define TOUCH_RIGHT_X           64
#define TOUCH_RIGHT_OFFSET_Y    64
#define TOUCH_JUMP_OFFSET_X     64 //Offset from right side of screen
#define TOUCH_JUMP_OFFSET_Y     64

//Touchscreen button size
#define TOUCH_BUTTON_WIDTH      64
#define TOUCH_BUTTON_HEIGHT     64

//Touchscreen button opacity
#define TOUCH_BUTTON_OPACITY    114



//==========================================================================
// Constants: audio
//

//Sound effects
enum {
	SFX_COIN                    = 0,
	SFX_CRATE                   = 1,
	SFX_ERROR                   = 2,
	SFX_FALL                    = 3,
	SFX_HIT                     = 4,
	SFX_HOLE                    = 5,
	SFX_RESPAWN                 = 6,
	SFX_SCORE                   = 7,
	SFX_SELECT                  = 8,
	SFX_SLIP                    = 9,
	SFX_SPRING                  = 10,
	SFX_TIME                    = 11,
	NUM_SFX                     = 12,
};

//Background music (BGM) tracks
enum {
	BGMTITLE                    = 0,
	BGM1                        = 1,
	BGM2                        = 2,
	BGM3                        = 3,
};


//==========================================================================
// Constants: graphics
//

//Sprites
enum {
	SPR_NULL                    = 0,
	SPR_BANANA_PEEL             = 1,
	SPR_BEARDED_MAN_STAND       = 2,
	SPR_BEARDED_MAN_WALK        = 3,
	SPR_BEARDED_MAN_JUMP        = 4,
	SPR_BG_BLACK                = 5,
	SPR_BG_SKY1                 = 6,
	SPR_BG_SKY2                 = 7,
	SPR_BG_SKY3                 = 8,
	SPR_BIRD                    = 9,
	SPR_BUS                     = 10,
	SPR_BUS_DOOR                = 11,
	SPR_BUS_REAR_CHARACTER_1    = 12,
	SPR_BUS_REAR_CHARACTER_2    = 13,
	SPR_BUS_REAR_CHARACTER_3    = 14,
	SPR_BUS_ROUTE               = 15,
	SPR_BUS_STOP_SIGN           = 16,
	SPR_BUS_WHEEL               = 17,
	SPR_CAR_BLUE                = 18,
	SPR_CAR_SILVER              = 19,
	SPR_CAR_YELLOW              = 20,
	SPR_CAR_WHEEL               = 21,
	SPR_CHARSET_WHITE           = 22,
	SPR_CHARSET_GREEN           = 23,
	SPR_CHARSET_GRAY            = 24,
	SPR_COIN_SILVER             = 25,
	SPR_COIN_GOLD               = 26,
	SPR_COIN_SPARK_SILVER       = 27,
	SPR_COIN_SPARK_GOLD         = 28,
	SPR_CRACK_PARTICLE          = 29,
	SPR_CRATE                   = 30,
	SPR_DEEP_HOLE_LEFT_FG       = 31,
	SPR_DUNG                    = 32,
	SPR_ERROR                   = 33,
	SPR_FLAGMAN                 = 34,
	SPR_GUSH_TOP                = 35,
	SPR_GUSH_MIDDLE             = 36,
	SPR_GUSH_CRACK              = 37,
	SPR_GUSH_HOLE               = 38,
	SPR_HEN                     = 39,
	SPR_HYDRANT                 = 40,
	SPR_LOGO_SMALL              = 41,
	SPR_LOGO_LARGE              = 42,
	SPR_MEDAL1                  = 43,
	SPR_MEDAL2                  = 44,
	SPR_MEDAL3                  = 45,
	SPR_OVERHEAD_SIGN           = 46,
	SPR_OVERHEAD_SIGN_BASE_TOP  = 47,
	SPR_OVERHEAD_SIGN_BASE_MIDDLE = 48,
	SPR_OVERHEAD_SIGN_BASE_BOTTOM = 49,
	SPR_PASSAGEWAY_LEFT_FG      = 50,
	SPR_PASSAGEWAY_RIGHT_FG     = 51,
	SPR_PASSAGEWAY_RIGHT_CLOSED = 52,
	SPR_PAUSE                   = 53,
	SPR_PLAYER_STAND            = 54,
	SPR_PLAYER_WALK             = 55,
	SPR_PLAYER_JUMP             = 56,
	SPR_PLAYER_GRABROPE         = 57,
	SPR_PLAYER_THROWBACK        = 58,
	SPR_PLAYER_SLIP             = 59,
	SPR_PLAYER_RUN              = 60,
	SPR_PLAYER_CLEAN_DUNG       = 61,
	SPR_POLE                    = 62,
	SPR_PUSH_ARROW              = 63,
	SPR_ROPE_VERTICAL           = 64,
	SPR_ROPE_HORIZONTAL_LEFT    = 65,
	SPR_ROPE_HORIZONTAL_MIDDLE  = 66,
	SPR_ROPE_HORIZONTAL_RIGHT   = 67,
	SPR_SPRING                  = 68,
	SPR_TRUCK                   = 69,
	SPR_LEVEL_BLOCK_0           = 70,
	SPR_LEVEL_BLOCK_1           = 71,
	SPR_LEVEL_BLOCK_2           = 72,
	SPR_LEVEL_BLOCK_3           = 73,
	SPR_LEVEL_BLOCK_4           = 74,
	SPR_LEVEL_BLOCK_5           = 75,
	SPR_LEVEL_BLOCK_6           = 76,
	SPR_LEVEL_BLOCK_7           = 77,
	SPR_LEVEL_BLOCK_8           = 78,
	SPR_LEVEL_BLOCK_9           = 79,
	SPR_LEVEL_BLOCK_10          = 80,
	SPR_LEVEL_BLOCK_11          = 81,
	SPR_LEVEL_BLOCK_12          = 82,
	SPR_LEVEL_BLOCK_13          = 83,
	SPR_LEVEL_BLOCK_14          = 84,
	SPR_LEVEL_BLOCK_15          = 85,
	SPR_LEVEL_BLOCK_16          = 86,
	SPR_LEVEL_BLOCK_17          = 87,
	SPR_LEVEL_BLOCK_18          = 88,
	SPR_LEVEL_BLOCK_19          = 89,
	SPR_LEVEL_BLOCK_20          = 90,
	SPR_LEVEL_BLOCK_21          = 91,
	SPR_MENU_PLAY               = 92,
	SPR_MENU_PLAY_SELECTED      = 93,
	SPR_MENU_TRYAGAIN           = 94,
	SPR_MENU_TRYAGAIN_SELECTED  = 95,
	SPR_MENU_JUKEBOX            = 96,
	SPR_MENU_JUKEBOX_SELECTED   = 97,
	SPR_MENU_SETTINGS           = 98,
	SPR_MENU_SETTINGS_SELECTED  = 99,
	SPR_MENU_ABOUT              = 100,
	SPR_MENU_ABOUT_SELECTED     = 101,
	SPR_MENU_QUIT               = 102,
	SPR_MENU_QUIT_SELECTED      = 103,
	SPR_MENU_RETURN             = 104,
	SPR_MENU_RETURN_SELECTED    = 105,
	SPR_MENU_AUDIO_ON           = 106,
	SPR_MENU_AUDIO_ON_SELECTED  = 107,
	SPR_MENU_AUDIO_OFF          = 108,
	SPR_MENU_AUDIO_OFF_SELECTED = 109,
	SPR_MENU_CONFIRM            = 110,
	SPR_MENU_CONFIRM_SELECTED   = 111,
	SPR_MENU_CANCEL             = 112,
	SPR_MENU_CANCEL_SELECTED    = 113,
	SPR_MENU_RETURN_SMALL       = 114,
	SPR_MENU_RETURN_SMALL_SELECTED = 115,
	SPR_MENU_1                  = 116,
	SPR_MENU_1_SELECTED         = 117,
	SPR_MENU_2                  = 118,
	SPR_MENU_2_SELECTED         = 119,
	SPR_MENU_3                  = 120,
	SPR_MENU_3_SELECTED         = 121,
	SPR_MENU_4                  = 122,
	SPR_MENU_4_SELECTED         = 123,
	SPR_MENU_5                  = 124,
	SPR_MENU_5_SELECTED         = 125,
	SPR_MENU_LOCKED             = 126,
	SPR_MENU_BORDER_LEFT        = 127,
	SPR_MENU_BORDER_LEFT_SELECTED = 128,
	SPR_MENU_BORDER_LEFT_DISABLED = 129,
	SPR_MENU_BORDER_TOP         = 130,
	SPR_MENU_BORDER_TOP_SELECTED  = 131,
	SPR_MENU_BORDER_TOP_DISABLED  = 132,
	SPR_MENU_BORDER_TOPLEFT     = 133,
	SPR_MENU_BORDER_TOPLEFT_SELECTED = 134,
	SPR_MENU_BORDER_TOPLEFT_DISABLED = 135,
	SPR_SCANLINE                = 136,
	SPR_TOUCH_LEFT              = 137,
	SPR_TOUCH_LEFT_HELD         = 138,
	SPR_TOUCH_RIGHT             = 139,
	SPR_TOUCH_RIGHT_HELD        = 140,
	SPR_TOUCH_JUMP              = 141,
	SPR_TOUCH_JUMP_HELD         = 142,
};

//Logo width in pixels
#define LOGO_WIDTH_SMALL        224
#define LOGO_WIDTH_LARGE        296



//==========================================================================
// Constants: menu
//

#define MENU_MAX_STACK_SIZE     8
#define MENU_MAX_ITEMS          16

//Cursor movement directions
enum {
	MENUDIR_NONE                = -1,
	MENUDIR_UP                  = 0,
	MENUDIR_DOWN                = 1,
	MENUDIR_LEFT                = 2,
	MENUDIR_RIGHT               = 3,
};

//Item alignment
enum {
	ALIGN_CENTER                = 0,
	ALIGN_TOPLEFT               = 1,
	ALIGN_TOPRIGHT              = 2,
};

//Menu types
enum {
	MENU_MAIN                   = 0,
	MENU_DIFFICULTY             = 1,
	MENU_LEVEL                  = 2,
	MENU_JUKEBOX                = 3,
	MENU_SETTINGS               = 4,
	MENU_DISPLAY_SETTINGS       = 5,
	MENU_VSCREEN_SIZE           = 6,
	MENU_VSCREEN_WIDTH          = 7,
	MENU_VSCREEN_HEIGHT         = 8,
	MENU_WINDOW_SCALE           = 9,
	MENU_AUDIO_SETTINGS         = 10,
	MENU_ABOUT                  = 11,
	MENU_CREDITS                = 12,
	MENU_PAUSE                  = 13,
	MENU_TRYAGAIN_PAUSE         = 14,
	MENU_TRYAGAIN_TIMEUP        = 15,
	MENU_QUIT                   = 16,
	MENU_ERROR                  = 17,
};

//Menu icons (note: the order must be the same as the SPR_* constants
//corresponding to the icons)
enum {
	MENUICON_NONE               = 0,
	MENUICON_PLAY               = 1,
	MENUICON_TRYAGAIN           = 2,
	MENUICON_JUKEBOX            = 3,
	MENUICON_SETTINGS           = 4,
	MENUICON_ABOUT              = 5,
	MENUICON_QUIT               = 6,
	MENUICON_RETURN             = 7,
	MENUICON_AUDIO_ON           = 8,
	MENUICON_AUDIO_OFF          = 9,
	MENUICON_CONFIRM            = 10,
	MENUICON_CANCEL             = 11,
	MENUICON_RETURN_SMALL       = 12,
	MENUICON_1                  = 13,
	MENUICON_2                  = 14,
	MENUICON_3                  = 15,
	MENUICON_4                  = 16,
	MENUICON_5                  = 17,
	MENUICON_LOCKED             = 18,
};

//Menu item value types
enum {
	VALUE_NONE                  = 0,
	VALUE_INT1                  = 1, //Integer (1 digit)
	VALUE_INT3                  = 2, //Integer (3 digits)
	VALUE_ON_OFF                = 3, //(0 = off; 1 = on)
	VALUE_AUTO_MANUAL           = 4, //(0 = manual; 1 = auto)
};

//Menu action types
enum {
	MENUACT_NONE                = 0,
	MENUACT_TITLE               = 1, //Go to title screen
	MENUACT_PLAY                = 2,
	MENUACT_RESUME              = 3,
	MENUACT_TRY_AGAIN           = 4,
	MENUACT_QUIT                = 5,
};



//==========================================================================
// Constants: level loading
//

#define MAX_LEVEL_ENTRIES       256
#define MAX_OCCUPIED_AREAS      256

//Level entry types
enum {
	LVLENTRY_BANANA_PEEL        = 0,
	LVLENTRY_CAR_BLUE           = 1,
	LVLENTRY_CAR_SILVER         = 2,
	LVLENTRY_CAR_YELLOW         = 3,
	LVLENTRY_COIN_SILVER        = 4,
	LVLENTRY_COIN_GOLD          = 5,
	LVLENTRY_CRATES             = 6,
	LVLENTRY_DEEP_HOLE          = 7,
	LVLENTRY_GUSH               = 8,
	LVLENTRY_GUSH_CRACK         = 9,
	LVLENTRY_HYDRANT            = 10,
	LVLENTRY_OVERHEAD_SIGN      = 11,
	LVLENTRY_PASSAGEWAY         = 12,
	LVLENTRY_PASSAGEWAY_ARROW   = 13,
	LVLENTRY_RESPAWN_POINT      = 14,
	LVLENTRY_ROPE               = 15,
	LVLENTRY_SPRING             = 16,
	LVLENTRY_TRIGGER_CAR_BLUE   = 17,
	LVLENTRY_TRIGGER_CAR_SILVER = 18,
	LVLENTRY_TRIGGER_CAR_YELLOW = 19,
	LVLENTRY_TRIGGER_HEN        = 20,
	LVLENTRY_TRUCK              = 21,
};



//==========================================================================
// Constants: gameplay
//

//Maximum numbers
#define MAX_COINS               128
#define MAX_BANANA_PEELS        48
#define MAX_GUSHES              32
#define MAX_PUSHABLE_CRATES     4
#define MAX_CUTSCENE_OBJECTS    2
#define MAX_SOLIDS              96
#define MAX_TRIGGERS            8
#define MAX_MOVING_PEELS        2
#define MAX_COIN_SPARKS         16
#define MAX_CRACK_PARTICLES     16
#define MAX_BUS_STOP_SIGNS      2
#define MAX_LEVEL_COLUMNS       480
#define MAX_OVERHEAD_SIGNS      8
#define MAX_PARKED_VEHICLES     8
#define MAX_DEEP_HOLES          32
#define MAX_PASSAGEWAYS         4
#define MAX_ROPES               4
#define MAX_SPRINGS             16
#define MAX_RESPAWN_POINTS      32

//A level block is the basic unit for positioning objects in the level
#define LEVEL_BLOCK_SIZE        (TILE_SIZE * 3)
#define VSCREEN_MAX_WIDTH_LEVEL_BLOCKS (VSCREEN_MAX_WIDTH / LEVEL_BLOCK_SIZE)

//Y position of the floor
#define FLOOR_Y                 264

//Y position of a passageway bottom
#define PASSAGEWAY_BOTTOM_Y     360

//Distance between light poles
#define POLE_DISTANCE           384

//There are at most two moving banana peels at a time, one because the player
//character has slipped on it and another because it has been thrown
enum {
	MOVING_PEEL_SLIPPED         = 0,
	MOVING_PEEL_THROWN          = 1,
};

//Level column hole types
enum {
	HOLE_NONE                   = 0,
	HOLE_DEEP_LEFT              = 1,
	HOLE_DEEP_MIDDLE            = 2,
	HOLE_DEEP_RIGHT             = 3,
	HOLE_PASSAGEWAY_LEFT        = 4,
	HOLE_PASSAGEWAY_MIDDLE      = 5,
	HOLE_PASSAGEWAY_RIGHT       = 6,
};

//Solid types
enum {
	SOL_FULL                    = 0,
	SOL_VERTICAL                = 1,
	SOL_SLOPE_UP                = 2,
	SOL_SLOPE_DOWN              = 3,
	SOL_KEEP_ON_TOP             = 4,
	SOL_PASSAGEWAY_ENTRY        = 5,
	SOL_PASSAGEWAY_EXIT         = 6,
};

//Parked vehicle types
enum {
	PARKED_CAR_BLUE             = 0,
	PARKED_CAR_SILVER           = 1,
	PARKED_CAR_YELLOW           = 2,
	PARKED_TRUCK                = 3,
};

//Characters that can appear at the bus front door
enum {
	BUS_FRONT_CHAR_NONE         = 0,
	BUS_FRONT_CHAR_PLAYER       = 1,
	BUS_FRONT_CHAR_BEARDED_MAN  = 2,
};

//Even if the player presses the jump button before the character hits the
//floor, a timer is started and a jump is triggered if the character hits
//the floor before this amount of time passes
#define JUMP_TIMEOUT            SECS_02

//Player character's bounding box and height
#define PLAYER_BOX_OFFSET_X     8
#define PLAYER_BOX_WIDTH        12
#define PLAYER_HEIGHT_NORMAL    60
#define PLAYER_HEIGHT_SLIP      38

//Player character's states
enum {
	PLAYER_STATE_NORMAL         = 0,
	PLAYER_STATE_SLIP           = 1,
	PLAYER_STATE_GETUP          = 2,
	PLAYER_STATE_THROWBACK      = 3,
	PLAYER_STATE_GRABROPE       = 4,
	PLAYER_STATE_FLICKER        = 5,
	PLAYER_STATE_INACTIVE       = 6,
};

//Player character's animation types
enum {
	PLAYER_ANIM_STAND           = 0,
	PLAYER_ANIM_WALK            = 1,
	PLAYER_ANIM_WALKBACK        = 2,
	PLAYER_ANIM_JUMP            = 3,
	PLAYER_ANIM_SLIP            = 4,
	PLAYER_ANIM_SLIPREV         = 5, //Reverse slip
	PLAYER_ANIM_THROWBACK       = 6,
	PLAYER_ANIM_GRABROPE        = 7,
};

//Car colors
#define CAR_BLUE                0
#define CAR_SILVER              1
#define CAR_YELLOW              2

//Triggered objects (other than the car colors above)
#define TRIGGER_HEN             3

//Objects with a fixed Y position
#define BUS_Y                   128
#define BUS_STOP_SIGN_Y         176
#define POLE_Y                  120
#define GUSH_CRACK_Y            260
#define GUSH_INITIAL_Y          232
#define HYDRANT_Y               240
#define PARKED_CAR_Y            208
#define PARKED_TRUCK_Y          136
#define ROPE_Y                  144
#define PUSHABLE_CRATE_Y        240
#define PASSING_CAR_Y           184
#define HEN_Y                   224

//Camera velocity
#define CAMERA_XVEL             PXS_720
#define CAMERA_YVEL             PXS_408

//Animations
enum {
	ANIM_PLAYER                 = 0,
	ANIM_COINS                  = 1,
	ANIM_GUSHES                 = 2,
	ANIM_HIT_SPRING             = 3,
	ANIM_CRACK_PARTICLES        = 4,
	ANIM_BUS_WHEELS             = 5,
	ANIM_BUS_DOOR_REAR          = 6,
	ANIM_BUS_DOOR_FRONT         = 7,
	ANIM_CAR_WHEELS             = 8,
	ANIM_HEN                    = 9,
	ANIM_COIN_SPARKS            = 10, //16 positions starting at 10
	ANIM_CUTSCENE_OBJECTS       = 26, //2 positions starting at 26
	NUM_ANIMS                   = 28
};

//Cutscene object types
enum {
	COBJ_NONE                   = 0,
	COBJ_PLAYER_STAND           = 1,
	COBJ_PLAYER_WALK            = 2,
	COBJ_PLAYER_RUN             = 3,
	COBJ_PLAYER_CLEAN_DUNG      = 4,
	COBJ_BEARDED_MAN_STAND      = 5,
	COBJ_BEARDED_MAN_WALK       = 6,
	COBJ_BEARDED_MAN_JUMP       = 7,
	COBJ_BIRD                   = 8,
	COBJ_DUNG                   = 9,
	COBJ_FLAGMAN                = 10,
};

//Sequence types
enum {
	SEQ_NORMAL_PLAY_START       = 0,
	SEQ_NORMAL_PLAY             = 1,
	SEQ_INITIAL                 = 10,
	SEQ_BUS_LEAVING             = 20,
	SEQ_TIMEUP_BUS_NEAR         = 30,
	SEQ_TIMEUP_BUS_FAR          = 40,
	SEQ_GOAL_REACHED            = 50,
	SEQ_GOAL_REACHED_SCENE1     = 60,
	SEQ_GOAL_REACHED_SCENE2     = 70,
	SEQ_GOAL_REACHED_SCENE3     = 80,
	SEQ_GOAL_REACHED_SCENE4     = 90,
	SEQ_GOAL_REACHED_SCENE5     = 100,
	SEQ_ENDING                  = 110,
	SEQ_FINISHED                = 255,
};



//==========================================================================
// Structs: display parameters and configuration
//

typedef struct {
	//Size of the game's virtual screen
	int                         vscreen_width;
	int                         vscreen_height;

	//Size of the game's window (when in windowed mode) or of the entire
	//physical screen (when in fullscreen mode)
	int                         win_width;
	int                         win_height;

	//Screen scale
	int                         scale;
} DisplayParams;

typedef struct {
	//Display
	bool                        fullscreen;
	bool                        fixed_window_mode;
	int                         window_scale;
	bool                        scanlines_enabled;

	//Virtual screen size
	bool                        vscreen_auto_size;
	int                         vscreen_width;
	int                         vscreen_height;

	//Audio
	bool                        audio_enabled;
	bool                        music_enabled;
	bool                        sfx_enabled;

	//Touchscreen
	bool                        touch_enabled;
	bool                        touch_buttons_enabled; //Left, Right, and Jump buttons
	bool                        show_touch_controls;

	//Game progress
	int                         progress_level;
	int                         progress_difficulty;
	bool                        progress_cheat;

	//Path to assets directory
	char                        assets_dir[512];
} Config;



//==========================================================================
// Structs: input
//

//Stores an input action (INPUT_* constants) and the corresponding raylib
//constant for a key on the keyboard
typedef struct {
	int                         key;
	int                         action;
} InputActionKey;

//Stores an input action (INPUT_* constants) and the corresponding raylib
//constant for a gamepad button
typedef struct {
	int                         button;
	int                         action;
} InputActionButton;



//==========================================================================
// Structs: menu
//

typedef struct {
	int                         align;
	int                         offset_x;
	int                         offset_y;
	int                         width;
	int                         height;
	const char*                 caption;
	int                         value_type; //VALUE_* constants
	int                         value;
	int                         icon; //MENUICON_* constants
	int                         targets[4]; //One target for each of the four directions
	bool                        disabled;
	bool                        hidden;
} MenuItem;

typedef struct {
	int                         type;
	int                         selected_item;
} MenuStackEntry;

typedef struct {
	const char*                 display_name;

	int                         stack_size;
	MenuStackEntry              stack[MENU_MAX_STACK_SIZE];

	int                         num_items;
	MenuItem                    items[MENU_MAX_ITEMS];

	char                        text[512];
	int                         text_length;
	int                         text_offset_x; //Offset from center of screen in 8x8 tiles
	int                         text_offset_y;
	int                         text_width; //Width and height in 8x8 tiles
	int                         text_height;
	bool                        text_border;

	int                         selected_difficulty;
	int                         selected_level_num;

	bool                        level_selected;
	bool                        use_cursor;
	bool                        show_logo;
	bool                        green_bg;
	bool                        show_frame;
	bool                        fill_screen;

	int action; //MENUACT_* constants
} MenuCtx;



//==========================================================================
// Structs: gameplay
//

typedef struct {
	fixed                       x;
	fixed                       y;
	fixed                       xvel;
	fixed                       yvel;

	int                         xdest;
	int                         xmin;
	int                         xmax;

	int                         follow_player_min_x;
	int                         follow_player_max_x;
	bool                        follow_player;

	bool                        fixed_at_leftmost;
	bool                        fixed_at_rightmost;
} PlayCamera;

typedef struct {
	fixed                       x;
	fixed                       y;
	fixed                       xvel;
	fixed                       yvel;
	fixed                       acc;
	fixed                       dec;
	fixed                       grav;

	int                         state;     //PLAYER_STATE_* constants
	int                         anim_type; //Animation type
	int                         height;
	int                         flicker_delay;

	bool                        on_floor;
	bool                        fell; //Fell into a deep hole

	fixed                       old_x;
	fixed                       old_y;
	int                         old_state;
	int                         old_anim_type;
} Player;

typedef struct {
	fixed                       x;
	fixed                       xvel;
	fixed                       acc;

	int                         route_sign;

	//Characters at the doors
	int                         num_rear_characters;
	int                         front_character; //BUS_FRONT_CHAR_* constants
} Bus;

//Rope grabbed by the player character
typedef struct {
	fixed                       x;
	fixed                       xvel;
	int                         xmin; 
	int                         xmax;

	 //Index of the rope within PlayCtx.ropes[] (-1 if none)
	int                         index;
} GrabbedRope;

//The car that appears when triggered and throws a banana peel
typedef struct {
	fixed                       x;
	fixed                       xvel;

    //Throw a banana peel when the car reaches this X position
	int                         peel_throw_x;

	int                         color; //CAR_* constants
	bool                        threw_peel;
} PassingCar;

//Hen
typedef struct {
	fixed                       x;
	fixed                       xvel;
	fixed                       acc;
} Hen;

//Animation
typedef struct {
	int                         frame;
	int                         num_frames;
	int                         delay;
	int                         max_delay;
	bool                        running;
	bool                        reverse;
	bool                        loop;
} Anim;

typedef struct {
	int                         x;
	int                         y;
	bool                        gold;
} Coin;

typedef struct {
	int                         x;
	int                         y;
} BananaPeel;

typedef struct {
	int                         x; //Can be an int because gushes never move horizontally
	fixed                       y;
	fixed                       yvel;
	int                         ydest; //Destination Y position
	const int*                  move_pattern;
	int                         move_pattern_pos;
	bool                        is_crack;
} Gush;

typedef struct {
	fixed                       x;
	int                         xmax;
	bool                        show_arrow;
	bool                        pushed;
} PushableCrate;

typedef struct {
	fixed                       x;
	fixed                       y;
	fixed                       xvel;
	fixed                       yvel;
	fixed                       acc;
	fixed                       grav;
	int                         type;
} CutsceneObject;

//An invisible area the player character cannot pass through, which is placed
//along with the floor, crates, and so on, although pushable crates are handled
//separately because they move
typedef struct {
	int                         type;
	int                         left;
	int                         right;
	int                         top;
	int                         bottom;
} Solid;

//When the player character reaches the X position of a trigger (regardless of
//Y position), either a passing car or a hen appears
typedef struct {
	int                         x;

	//CAR_BLUE, CAR_SILVER, CAR_YELLOW, or TRIGGER_HEN
	int                         what;
} Trigger;

//Arrow indicating that a crate is pushable
typedef struct {
	fixed                       xoffs;
	fixed                       xvel;
	int                         delay;
} PushArrow;

//Moving banana peel
typedef struct {
	fixed                       x;
	fixed                       y;
	fixed                       xvel;
	fixed                       yvel;
	fixed                       grav;

	//Destination position
	int xdest;
	int ydest;
} MovingPeel;

typedef struct {
	int                         x;
	int                         y;
	bool                        gold;
} CoinSpark;

typedef struct {
	fixed                       x;
	fixed                       y;
	fixed                       xvel;
	fixed                       yvel;
	fixed                       grav;
} CrackParticle;

typedef struct {
	int                         x;
} BusStopSign;

typedef struct {
	int                         hole_type;  //HOLE_* constants
	int                         num_crates; //Number of stacked unpushable crates
	bool                        has_hydrant;
	bool                        has_rope;
} LevelColumn;

typedef struct {
	int                         x;
	int                         y;
} OverheadSign;

typedef struct {
	int                         type; //PARKED_* constants
	int                         x;
} ParkedVehicle;

//Underground passageway
typedef struct {
	int                         x;
	int                         width;
} Passageway;

typedef struct {
	int                         x;
} Rope;

typedef struct {
	int                         x;
	int                         y;
} Spring;

//Position the player character can reappear at after falling into a deep hole
typedef struct {
	int                         x;
	int                         y;
} RespawnPoint;

//Gameplay context
typedef struct {
	int                         difficulty;
	int                         level_num;
	int                         score;

	bool                        time_running;
	bool                        time_up;
	bool                        goal_reached;
	bool                        counting_score;
	bool                        can_pause;
	bool                        last_level; //Last level of current difficulty
	bool                        ending;     //True if it is the ending sequence

	int                         time;
	int                         time_delay;

	//Bitfield with the passageways whose exits have been opened
	int                         passageway_opened_exits;

	//Index within passageways[] of the passageway the player character is in,
	//if any, or -1 if none
	int                         cur_passageway;

	//Index within springs[] of the last spring hit by the player character
	int                         hit_spring;

	int                         pole_x;
	int                         crate_push_remaining;
	int                         next_trigger;

	int                         next_coin_spark;
	int                         next_crack_particle;

	//Sequence
	int                         sequence_delay;
	int                         sequence_step;
	bool                        skip_initial_sequence;
	bool                        wipe_in;
	bool                        wipe_out;
	bool                        player_reached_flagman;
	bool                        hen_reached_flagman;
	bool                        bus_reached_flagman;

	PlayCamera                  camera;
	Player                      player;
	Bus                         bus;
	GrabbedRope                 grabbed_rope;
	PassingCar                  passing_car;
	Hen                         hen;

	//Animations
	Anim                        anims[NUM_ANIMS];

	int                         num_coins;
	int                         num_banana_peels;
	int                         num_gushes;

	Coin                        coins[MAX_COINS];
	BananaPeel                  banana_peels[MAX_BANANA_PEELS];
	Gush                        gushes[MAX_GUSHES];
	PushableCrate               pushable_crates[MAX_PUSHABLE_CRATES];
	CutsceneObject              cutscene_objects[MAX_CUTSCENE_OBJECTS];

	PushArrow                   push_arrow;
	MovingPeel                  moving_peels[MAX_MOVING_PEELS];
	CoinSpark                   coin_sparks[MAX_COIN_SPARKS];
	CrackParticle               crack_particles[MAX_CRACK_PARTICLES];

	//The data below does not change until another level is loaded

	int                         num_level_columns;
	int                         level_size_pixels;
	int                         sky_color;
	int                         bgm;
	int                         goal_scene; //Which of the five cutscenes to use when reaching the goal (1-5)
	int                         num_overhead_signs;
	int                         num_parked_vehicles;
	int                         num_ropes;
	int                         num_springs;
	int                         num_respawn_points;
	int                         num_solids;
	int                         num_triggers;

	BusStopSign                 bus_stop_signs[MAX_BUS_STOP_SIGNS];
	LevelColumn                 level_columns[MAX_LEVEL_COLUMNS];
	OverheadSign                overhead_signs[MAX_OVERHEAD_SIGNS];
	ParkedVehicle               parked_vehicles[MAX_PARKED_VEHICLES];
	Passageway                  passageways[MAX_PASSAGEWAYS];
	Rope                        ropes[MAX_ROPES];
	Spring                      springs[MAX_SPRINGS];
	RespawnPoint                respawn_points[MAX_RESPAWN_POINTS];
	Solid                       solids[MAX_SOLIDS];
	Trigger                     triggers[MAX_TRIGGERS];
} PlayCtx;



//==========================================================================
// Macros
//

#define ARRAY_LENGTH(arr)       (sizeof(arr) / sizeof(arr[0]))

#endif //ALEXVSBUS_DEFS_H

