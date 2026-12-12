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
 * renderer.c
 *
 * Description:
 * Rendering of graphics
 *
 */

//------------------------------------------------------------------------------

#include "defs.h"

#include <raylib.h>
#include <rlgl.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

//stb_image library configuration
#define STBI_ONLY_PNG
#define STBI_MAX_DIMENSIONS 2048
#define STBI_MALLOC RL_MALLOC
#define STBI_FREE RL_FREE
#define STBI_REALLOC RL_REALLOC
#define STBI_NO_STDIO
#define STBI_NO_THREAD_LOCALS

//Prevent build from failing when using the Tiny C Compiler
#ifdef __TINYC__
#define STBI_NO_SIMD
#endif

#define STB_IMAGE_IMPLEMENTATION
#include "external/stb_image.h"

//------------------------------------------------------------------------------

//From menu.c
bool menu_is_open();
int menu_center_tile_y();
int menu_item_x(MenuItem* item);
int menu_item_y(MenuItem* item);

//From data.c
extern const int data_sprites[];
extern const int data_player_anim_sprites[];
extern const int data_parked_vehicle_sprites[];
extern const int data_cutscene_object_sprites[];
extern const int data_level_column_blocks[];

//------------------------------------------------------------------------------

static RenderTexture2D vscreen;
static Texture2D gfx;

static DisplayParams* display_params;
static Config* config;
static PlayCtx* play_ctx;
static MenuCtx* menu_ctx;

static bool save_failed;

static int draw_offset_x;
static int draw_offset_y;

static int draw_max_x;
static int draw_max_y;

//Whether or not flickering stuff is shown (toggled every frame)
static bool flicker_show;

//------------------------------------------------------------------------------

//Function prototypes
static void draw_play();
static void draw_hud();
static void draw_final_score();
static void draw_menu();
static void menu_value_to_string(MenuItem* item, char* str, int* len);
static void draw_menu_item(MenuItem* item, bool selected);
static void draw_menu_border(int x, int y, int width, int height,
		bool selected, bool disabled);
static void draw_texture(Texture2D texture, Rectangle src, Rectangle dst,
		bool hflip, bool vflip, int alpha);
static void draw_gfx(Rectangle src, Rectangle dst, bool vflip, bool hflip, int alpha);
static void draw_sprite_flip(int spr, int dx, int dy, int frame, bool hflip, bool vflip);
static void draw_sprite(int spr, int dx, int dy, int frame);
static void draw_sprite_stretch(int spr, int dx, int dy, int w, int h);
static void draw_char(char c, int color, int x, int y);
static void draw_digits(int value, int width, int x, int y);
static void draw_text(const char* text, int color, int x, int y);
static void draw_touch_buttons(int input_state);
static void draw_scanlines();

//------------------------------------------------------------------------------

bool renderer_init(DisplayParams* dp, Config* cfg, PlayCtx* pctx, MenuCtx* mctx)
{
	int width  = VSCREEN_MAX_WIDTH;
	int height = VSCREEN_MAX_HEIGHT;
	int format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;

	display_params = dp;
	config = cfg;
	play_ctx = pctx;
	menu_ctx = mctx;

	vscreen.id = rlLoadFramebuffer();
	if (vscreen.id <= 0) {
		return false;
	}

	rlEnableFramebuffer(vscreen.id);

	//Create color texture
	vscreen.texture.id      = rlLoadTexture(NULL, width, height, format, 1);
	vscreen.texture.width   = width;
	vscreen.texture.height  = height;
	vscreen.texture.format  = format;
	vscreen.texture.mipmaps = 1;

	vscreen.depth.id = 0;

	//Attach color texture and depth renderbuffer/texture to FBO
	rlFramebufferAttach(vscreen.id, vscreen.texture.id, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_TEXTURE2D, 0);

	rlDisableFramebuffer();

	rlTextureParameters(vscreen.texture.id, RL_TEXTURE_MIN_FILTER, RL_TEXTURE_FILTER_NEAREST);
	rlTextureParameters(vscreen.texture.id, RL_TEXTURE_MAG_FILTER, RL_TEXTURE_FILTER_NEAREST);

	return true;
}

bool renderer_load_gfx()
{
	char filename[530];
	int file_size = 0;
	unsigned char* file_data;
	void* img_data;
	int width;
	int height;
	int comp;
	int format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;

	snprintf(filename, ARRAY_LENGTH(filename), "%sgfx.png", config->assets_dir);

	file_data = LoadFileData(filename, &file_size);
	if (file_data == NULL) {
		return false;
	}

	img_data = stbi_load_from_memory(file_data, file_size, &width, &height, &comp, 4);
	RL_FREE(file_data);

	if (img_data == NULL) {
		return false;
	}

	if (width != 0 && height != 0) {
		gfx.id = rlLoadTexture(img_data, width, height, format, 1);
	}

	RL_FREE(img_data);

	gfx.width = width;
	gfx.height = height;
	gfx.format = format;
	gfx.mipmaps = 1;

	return true;
}

void renderer_draw(int screen_type, int input_state, int wipe_value)
{
	int vscreen_width  = display_params->vscreen_width;
	int vscreen_height = display_params->vscreen_height;
	int win_width  = display_params->win_width;
	int win_height = display_params->win_height;
	float scale = display_params->scale;

	Rectangle src;
	Rectangle dst;

	//Toggle flickering stuff
	flicker_show = !flicker_show;

	//Start drawing on the game's virtual screen
	BeginTextureMode(vscreen);

	draw_max_x = vscreen_width;
	draw_max_y = vscreen_height;

	//Clear virtual screen to black
	draw_sprite_stretch(SPR_BG_BLACK, 0, 0, vscreen_width, vscreen_height);

	switch (screen_type) {
		case SCR_MENU:
			if (!menu_ctx->fill_screen) {
				draw_play();
				draw_hud();
			}
			draw_menu();
			break;

		case SCR_FINALSCORE:
			draw_final_score();
			break;

		case SCR_PLAY:
			draw_play();
			draw_hud();
			break;
	}

	if (save_failed) {
		char* msg = "UNABLE TO SAVE GAME PROGRESS";
		int len = strlen(msg);
		int x = ((vscreen_width / TILE_SIZE) - len) / 2;

		draw_text(msg, TXTCOL_WHITE, TILE_SIZE * x, TILE_SIZE * 3);
	}

	//Draw screen wiping effects
	draw_sprite_stretch(SPR_BG_BLACK, 0, 0, vscreen_width, wipe_value);
	draw_sprite_stretch(SPR_BG_BLACK, 0, (vscreen_height - wipe_value),
		vscreen_width, wipe_value);

	//Finish drawing on vscreen
	EndTextureMode();

	//Start drawing on physical screen
	BeginDrawing();

	draw_max_x = win_width;
	draw_max_y = win_height;

	//Clear entire physical screen to black or green
	ClearBackground((Color){ 0x00, 0x00, 0x00 });
	if (menu_is_open() && menu_ctx->green_bg) {
		ClearBackground((Color){ 0x00, 0x55, 0x00 });
	}

	//Draw virtual screen on physical screen
	src.x = 0;
	src.y = (VSCREEN_MAX_HEIGHT - vscreen_height);
	src.width  =  vscreen_width;
	src.height =  vscreen_height;
	//The int casts are necessary in order to avoid display distortions
	dst.x = (int)(win_width  - (vscreen_width  * scale)) / 2;
	dst.y = (int)(win_height - (vscreen_height * scale)) / 2;
	dst.width  = vscreen_width  * scale;
	dst.height = vscreen_height * scale;
	draw_texture(vscreen.texture, src, dst, false, true, 255);

	draw_scanlines();

	if (screen_type == SCR_PLAY) {
		draw_touch_buttons(input_state);
	}

	EndDrawing();
}

void renderer_show_save_error(bool show)
{
	save_failed = show;
}

void renderer_cleanup()
{
	if (vscreen.id > 0) {
		if (vscreen.texture.id > 0) {
			rlUnloadTexture(vscreen.texture.id);
			vscreen.texture.id = 0;
		}

		rlUnloadFramebuffer(vscreen.id);
		vscreen.id = 0;
	}

	if (gfx.id > 0) {
		rlUnloadTexture(gfx.id);
		gfx.id = 0;
	}
}

//------------------------------------------------------------------------------

static void draw_play()
{
	PlayCtx* ctx = play_ctx;

	int vscreen_width  = display_params->vscreen_width;
	int vscreen_height = display_params->vscreen_height;

	//First level column to draw
	int first_column;

	int x, y, spr, frame;
	int camy, topcamy; //Current and topmost camera Y position
	int i, j;

	//Background color
	draw_sprite_stretch(ctx->sky_color, 0, 0, vscreen_width, vscreen_height);

	camy = (int)ctx->cam.y;

	//Determine topmost camera Y position from virtual screen (vscreen) height
	topcamy = 0;
	if (vscreen_height < 224) {
		topcamy = vscreen_height - 224;
	}

	if (camy < topcamy) {
		camy = topcamy;
	}

	draw_offset_x = (int)ctx->cam.x;
	draw_offset_y = camy - (vscreen_height - VSCREEN_MAX_HEIGHT);

	if (ctx->ending) {
		if (vscreen_width >= 480) {
			draw_offset_x -= 160;
		} else if (vscreen_width > 320) {
			draw_offset_x -= 112;
		}

		if (draw_offset_x < 0) {
			draw_offset_x = 0;
		}
	}

	first_column = draw_offset_x / LEVEL_BLOCK_SIZE;

	//Level blocks from level columns, including the background image, floor,
	//deep holes, and passageways, but not yet the crates
	for (i = 0; i < 9; i++) {
		for (j = 0; j < 21; j++) {
			int col = first_column + j;

			if (i < 3) { //Background image (common for all level column types)
				spr = SPR_LEVEL_BLOCK_0 + (i + 1);
			} else { //Floor, deep hole, or passageway
				int block_num;
				int hole_type;

				hole_type = HOLE_NONE;
				if (col < ctx->num_level_columns) {
					hole_type = ctx->level_columns[col].hole_type;
				}

				block_num = data_level_column_blocks[(hole_type * 8) + (i - 3)];

				spr = SPR_LEVEL_BLOCK_0 + block_num;
			}

			x = LEVEL_BLOCK_SIZE * col;
			y = LEVEL_BLOCK_SIZE * (i + 7);

			draw_sprite(spr, x, y, 0);
		}
	}

	//Unopened passageway exits
	for (i = 0; i < MAX_PASSAGEWAYS; i++) {
		int w = ctx->passageways[i].width;

		//Skip if the passageway exit has been opened
		if (ctx->passageway_opened_exits & (1 << i)) continue;

		spr = SPR_PASSAGEWAY_RIGHT_CLOSED;
		x = ctx->passageways[i].x + (w - LEVEL_BLOCK_SIZE);
		y = FLOOR_Y - 8;

		draw_sprite(spr, x, y, 0);
	}

	//Ending sequence traffic jam cars
	if (ctx->ending) {
		x = (int)ctx->bus.x + 400;
		y = PASSING_CAR_Y;
		frame = ctx->anims[ANIM_CAR_WHEELS].frame;
		spr = SPR_CAR_BLUE;

		//Draw six cars
		for (i = 0; i < 6; i++) {
			draw_sprite(spr, x, y, 0); //Car body
			draw_sprite(SPR_CAR_WHEEL, x + 16, y + 32, frame); //Rear wheel
			draw_sprite(SPR_CAR_WHEEL, x + 96, y + 32, frame); //Front wheel

			x += 136;

			//Next car color
			switch (spr) {
				case SPR_CAR_BLUE:   spr = SPR_CAR_SILVER; break;
				case SPR_CAR_SILVER: spr = SPR_CAR_YELLOW; break;
				case SPR_CAR_YELLOW: spr = SPR_CAR_BLUE;   break;
			}
		}
	}

	//Passing car
	if (ctx->car.x > 0) {
		x = (int)ctx->car.x;
		y = PASSING_CAR_Y;
		frame = ctx->anims[ANIM_CAR_WHEELS].frame;

		spr = SPR_CAR_BLUE;
		if (ctx->car.type == CAR_SILVER) {
			spr = SPR_CAR_SILVER;
		} else if (ctx->car.type == CAR_YELLOW) {
			spr = SPR_CAR_YELLOW;
		}

		draw_sprite(spr, x, y, 0); //Car body
		draw_sprite(SPR_CAR_WHEEL, x + 16, y + 32, frame); //Rear wheel
		draw_sprite(SPR_CAR_WHEEL, x + 96, y + 32, frame); //Front wheel
	}

	//Hen
	if (ctx->hen.x > 0) {
		frame = ctx->anims[ANIM_HEN].frame;
		draw_sprite(SPR_HEN, (int)ctx->hen.x, HEN_Y, frame);
	}

	//Bus if visible (400 is the width of the bus in pixels)
	x = (int)ctx->bus.x - draw_offset_x;
	if (x < vscreen_width && x + 400 > 0) {
		//Bus body
		x = (int)ctx->bus.x;
		y = BUS_Y;
		draw_sprite(SPR_BUS, x, y, 0);

		//Character at bus front door (if the door is not fully closed)
		if (ctx->anims[ANIM_BUS_DOOR_FRONT].frame != 0) {
			switch (ctx->bus.front_character) {
				case BUS_FRONT_CHAR_PLAYER:
					draw_sprite(SPR_PLAYER_STAND, x + 342, y + 36, 0);
					break;

				case BUS_FRONT_CHAR_BEARDED_MAN:
					draw_sprite(SPR_BEARDED_MAN_STAND, x + 337, y + 35, 0);
					break;
			}
		}

		//Characters at bus rear door (if the door is not fully closed)
		if (ctx->anims[ANIM_BUS_DOOR_REAR].frame != 0) {
			if (ctx->bus.num_rear_characters >= 1) {
				draw_sprite(SPR_BUS_REAR_CHARACTER_1, x + 72, y + 24, 0);
			}
			if (ctx->bus.num_rear_characters >= 2) {
				draw_sprite(SPR_BUS_REAR_CHARACTER_2, x + 64, y + 24, 0);
			}
			if (ctx->bus.num_rear_characters >= 3) {
				draw_sprite(SPR_BUS_REAR_CHARACTER_3, x + 80, y + 24, 0);
			}
		}

		//Bus route sign contents
		frame = ctx->bus.route_sign;
		draw_sprite(SPR_BUS_ROUTE, x + 308, y + 56, frame);

		//Bus wheels
		frame = ctx->anims[ANIM_BUS_WHEELS].frame;
		draw_sprite(SPR_BUS_WHEEL, x + 104, y + 80, frame);
		draw_sprite(SPR_BUS_WHEEL, x + 296, y + 80, frame);

		//Bus doors
		x = (int)ctx->bus.x;
		y = BUS_Y;
		frame = ctx->anims[ANIM_BUS_DOOR_REAR].frame;
		draw_sprite(SPR_BUS_DOOR, x + 64,  y + 16, frame);
		frame = ctx->anims[ANIM_BUS_DOOR_FRONT].frame;
		draw_sprite(SPR_BUS_DOOR, x + 344, y + 16, frame);
	}

	//Light poles (at most two are visible)
	draw_sprite(SPR_POLE, ctx->pole_x, POLE_Y, 0);
	draw_sprite(SPR_POLE, ctx->pole_x + POLE_DISTANCE, POLE_Y, 0);

	//Bus stop signs
	if (ctx->bus_stop_signs[0].x > 0) {
		x = ctx->bus_stop_signs[0].x;
		y = BUS_STOP_SIGN_Y;

		draw_sprite(SPR_BUS_STOP_SIGN, x, y, 0);
	}
	if (ctx->bus_stop_signs[1].x > 0) {
		x = ctx->bus_stop_signs[1].x;
		y = BUS_STOP_SIGN_Y;

		draw_sprite(SPR_BUS_STOP_SIGN, x, y, 0);
	}

	//Parked vehicles
	for (i = 0; i < ctx->num_parked_vehicles; i++) {
		int type = ctx->parked_vehicles[i].type;

		spr = data_parked_vehicle_sprites[type];
		x = ctx->parked_vehicles[i].x;
		y = (type == PARKED_TRUCK) ? PARKED_TRUCK_Y : PARKED_CAR_Y;

		draw_sprite(spr, x, y, 0);
	}

	//Unpushable crates (from level columns)
	for (i = 0; i < 21; i++) {
		int col = first_column + i;
		int h;

		if (col >= ctx->num_level_columns) break;

		h = ctx->level_columns[col].num_crates;

		if (h != 0) {
			for (j = 0; j < h; j++) {
				x = col * LEVEL_BLOCK_SIZE;
				y = (11 - h + j) * LEVEL_BLOCK_SIZE;

				draw_sprite(SPR_CRATE, x, y, 0);
			}
		}
	}

	//Hydrants and horizontal ropes (from level columns)
	for (i = 0; i < 21; i++) {
		int col = first_column + i;
		bool has_rope = false;
		bool next_has_rope = false;

		if (col >= ctx->num_level_columns) break;

		//Hydrant
		if (ctx->level_columns[col].has_hydrant) {
			x = col * LEVEL_BLOCK_SIZE;
			y = HYDRANT_Y;

			draw_sprite(SPR_HYDRANT, x, y, 0);
		}

		has_rope = ctx->level_columns[col].has_rope;
		if (col + 1 < ctx->num_level_columns) {
			next_has_rope = ctx->level_columns[col + 1].has_rope;
		}

		x = col * LEVEL_BLOCK_SIZE;
		y = ROPE_Y;

		//Rope middle
		if (has_rope) {
			draw_sprite(SPR_ROPE_HORIZONTAL_MIDDLE, x, y, 0);
		}

		//Rope left edge
		if (!has_rope && next_has_rope) {
			draw_sprite(SPR_ROPE_HORIZONTAL_LEFT, x + 10, y, 0);
		}

		//Rope right edge
		if (has_rope && !next_has_rope) {
			draw_sprite(SPR_ROPE_HORIZONTAL_RIGHT, x + 10, y, 0);
		}
	}

	//Pushable crates
	for (i = 0; i < MAX_PUSHABLE_CRATES; i++) {
		x = ctx->pushable_crates[i].x;
		y = PUSHABLE_CRATE_Y;

		//No more crates to draw
		if (x <= 0) break;

		draw_sprite(SPR_CRATE, x, y, 0);
	}

	//Overhead signs
	for (i = 0; i < ctx->num_overhead_signs; i++) {
		spr = SPR_OVERHEAD_SIGN;
		x = ctx->overhead_signs[i].x;
		y = ctx->overhead_signs[i].y;

		draw_sprite(spr, x, y, 0);
	}

	//Gushes and gush cracks
	for (i = 0; i < ctx->num_gushes; i++) {
		Gush* gush = &ctx->gushes[i];

		x = gush->x;
		y = gush->y;

		if (gush->is_crack) {
			draw_sprite(SPR_GUSH_CRACK, x, y, 0);
		} else {
			frame = ctx->anims[ANIM_GUSHES].frame;

			//Gush top
			draw_sprite(SPR_GUSH_TOP, x, y, frame);

			//Gush middle
			for (y = gush->y + 8; y < FLOOR_Y; y += LEVEL_BLOCK_SIZE) {
				draw_sprite(SPR_GUSH_MIDDLE, x, y, frame);
			}

			//Gush hole
			draw_sprite(SPR_GUSH_HOLE, x, FLOOR_Y - 1, 0);
		}
	}

	//Banana peels (not moving)
	for (i = 0; i < ctx->num_banana_peels; i++) {
		x = ctx->banana_peels[i].x;
		y = ctx->banana_peels[i].y;

		if (x > 0) {
			draw_sprite(SPR_BANANA_PEEL, x, y, 0);
		}
	}

	//Ropes (except the one being grabbed)
	for (i = 0; i < ctx->num_ropes; i++) {
		x = ctx->ropes[i].x;
		y = ROPE_Y + 5;

		//Skip if it is the rope being grabbed
		if (ctx->grabbed_rope.index == i) continue;

		if (x > 0) {
			draw_sprite(SPR_ROPE_VERTICAL, x, y, 0);
		}
	}

	//Grabbed rope
	if (ctx->grabbed_rope.index >= 0) {
		x = ctx->grabbed_rope.x;
		y = ROPE_Y + 5;

		draw_sprite(SPR_ROPE_VERTICAL, x, y, 0);
	}

	//Springs
	for (i = 0; i < ctx->num_springs; i++) {
		x = ctx->springs[i].x;
		y = ctx->springs[i].y;
		frame = 5;

		if (i == ctx->hit_spring) {
			frame = ctx->anims[ANIM_HIT_SPRING].frame;
		}

		draw_sprite(SPR_SPRING, x, y, frame);
	}

	//Cutscene objects
	for (i = 0; i < MAX_CUTSCENE_OBJECTS; i++) {
		CutsceneObject* cobj = &ctx->cutscene_objects[i];

		if (cobj->type == COBJ_NONE) continue;

		spr = data_cutscene_object_sprites[cobj->type];
		x = (int)cobj->x;
		y = (int)cobj->y;
		frame = ctx->anims[ANIM_CUTSCENE_OBJECTS + i].frame;
		draw_sprite(spr, x, y, frame);
	}

	//Medal icons (used in the ending sequence)
	if (ctx->player_reached_flagman) {
		x = (int)ctx->cutscene_objects[0].x + 4;
		y = 160;

		if (ctx->cutscene_objects[0].type == COBJ_PLAYER_RUN) {
			x += 8;
		}

		draw_sprite(SPR_MEDAL1, x, y, 0);
	}
	if (ctx->hen_reached_flagman) {
		x = (int)ctx->hen.x + 4;
		y = 184;
		draw_sprite(SPR_MEDAL2, x, y, 0);
	}
	if (ctx->bus_reached_flagman) {
		x = (int)ctx->bus.x + 347;
		y = 120;
		draw_sprite(SPR_MEDAL3, x, y, 0);
	}

	//Player character
	if (ctx->player.state != PLAYER_STATE_INACTIVE) {
		if (ctx->player.state != PLAYER_STATE_FLICKER || flicker_show) {
			spr = data_player_anim_sprites[ctx->player.anim_type];
			x = (int)ctx->player.x;
			y = (int)ctx->player.y;
			frame = ctx->anims[ANIM_PLAYER].frame;

			draw_sprite(spr, x, y, frame);
		}
	}

	//Deep hole and passageway foreground sprites (from level columns)
	for (i = 0; i < 21; i++) {
		int col = first_column + i;

		x = col * LEVEL_BLOCK_SIZE;
		y = FLOOR_Y;

		if (col >= ctx->num_level_columns) break;

		switch (ctx->level_columns[col].hole_type) {
			case HOLE_DEEP_LEFT:
				spr = SPR_DEEP_HOLE_LEFT_FG;
				break;

			case HOLE_PASSAGEWAY_LEFT:
				spr = SPR_PASSAGEWAY_LEFT_FG;
				break;

			case HOLE_PASSAGEWAY_RIGHT:
				spr = SPR_PASSAGEWAY_RIGHT_FG;
				break;

			default:
				continue;
		}

		draw_sprite(spr, x, y, 0);
	}

	//Moving banana peels
	for (i = 0; i < MAX_MOVING_PEELS; i++) {
		x = ctx->moving_peels[i].x;
		y = ctx->moving_peels[i].y;

		if (ctx->moving_peels[i].x > 0) {
			draw_sprite(SPR_BANANA_PEEL, x, y, 0);
		}
	}

	//Coins
	for (i = 0; i < ctx->num_coins; i++) {
		spr = ctx->coins[i].gold ? SPR_COIN_GOLD : SPR_COIN_SILVER;
		x = ctx->coins[i].x;
		y = ctx->coins[i].y;
		frame = ctx->anims[ANIM_COINS].frame;

		if (x > 0) {
			draw_sprite(spr, x, y, frame);
		}
	}

	//Overhead sign bases
	for (i = 0; i < ctx->num_overhead_signs; i++) {
		OverheadSign* sign = &ctx->overhead_signs[i];

		//No more overhead sign bases to draw
		if (sign->x <= 0) break;

		//Base top
		spr = SPR_OVERHEAD_SIGN_BASE_TOP;
		x = sign->x + 16;
		y = sign->y + 8;
		draw_sprite(spr, x, y, 0);

		//Base bottom
		spr = SPR_OVERHEAD_SIGN_BASE_BOTTOM;
		x = sign->x + 24;
		y = 248;
		draw_sprite(spr, x, y, 0);

		//Base middle
		spr = SPR_OVERHEAD_SIGN_BASE_MIDDLE;
		for (y = sign->y + 32; y < 248; y += LEVEL_BLOCK_SIZE) {
			draw_sprite(spr, x, y, 0);
		}

	}

	//Pushable crate arrows
	for (i = 0; i < MAX_PUSHABLE_CRATES; i++) {
		PushableCrate* crate = &ctx->pushable_crates[i];

		//No more crates to draw
		if (crate->x <= 0) break;

		if (crate->show_arrow) {
			x = crate->x - 48 + (int)ctx->push_arrow.xoffs;
			y = FLOOR_Y - 24;

			draw_sprite(SPR_PUSH_ARROW, x, y, 0);
		}
	}

	//Crack particles
	for (i = 0; i < MAX_CRACK_PARTICLES; i++) {
		x = (int)ctx->crack_particles[i].x;
		y = (int)ctx->crack_particles[i].y;
		frame = ctx->anims[ANIM_CRACK_PARTICLES].frame;

		if (x > 0) {
			draw_sprite(SPR_CRACK_PARTICLE, x, y, frame);
		}
	}

	//Coin sparks
	for (i = 0; i < MAX_COIN_SPARKS; i++) {
		x = ctx->coin_sparks[i].x;
		y = ctx->coin_sparks[i].y;

		if (x > 0) {
			bool gold = ctx->coin_sparks[i].gold;
			spr = gold ? SPR_COIN_SPARK_GOLD : SPR_COIN_SPARK_SILVER;
			frame = ctx->anims[ANIM_COIN_SPARKS + i].frame;
			draw_sprite(spr, x, y, frame);
		}
	}

	//Reset draw offset
	draw_offset_x = 0;
	draw_offset_y = 0;
}

static void draw_hud()
{
	int x, h;

	//Determine HUD height
	h = TILE_SIZE * 2;
	if (config->touch_enabled && display_params->vscreen_height > 224) {
		h = TILE_SIZE * 3;
	}
	if (save_failed) {
		h = TILE_SIZE * 4;
	}

	draw_sprite_stretch(SPR_BG_BLACK, 0, 0, display_params->vscreen_width, h);

	draw_text("SCORE", TXTCOL_WHITE, 0, 0);
	draw_digits(play_ctx->score, 6, 0, 8);

	x = (display_params->vscreen_width / 2) - (2 * TILE_SIZE);

	draw_text("TIME", TXTCOL_WHITE, x, 0);
	if (play_ctx->ending) {
		draw_text("--", TXTCOL_WHITE, x + TILE_SIZE, 8);
	} else {
		draw_digits(play_ctx->time, 2, x + TILE_SIZE, 8);
	}

	//Touchscreen pause button
	if (config->show_touch_controls && play_ctx->can_pause) {
		if (!menu_is_open()) {
			draw_sprite(SPR_PAUSE, display_params->vscreen_width - 24, 0, 0);
		}
	}
}

static void draw_final_score()
{
	int cx = (display_params->vscreen_width  / TILE_SIZE) / 2 * TILE_SIZE;
	int cy = (display_params->vscreen_height / TILE_SIZE) / 2 * TILE_SIZE;
	int x = 0;
	const char* msg = "";

	draw_text("SCORE:", TXTCOL_WHITE, cx - 7 * TILE_SIZE, cy - TILE_SIZE);
	draw_digits(play_ctx->score, 6, cx + 1 * TILE_SIZE, cy - TILE_SIZE);

	switch (play_ctx->difficulty) {
		case DIFFICULTY_NORMAL:
			x = cx - 12 * TILE_SIZE;
			msg = "GET READY FOR HARD MODE!";
			break;

		case DIFFICULTY_HARD:
			x = cx - 12 * TILE_SIZE;
			msg = "GET READY FOR SUPER MODE!";
			break;

		case DIFFICULTY_SUPER:
			x = cx - 4 * TILE_SIZE;
			msg = "THE  END";
			break;
	}

	draw_text(msg, TXTCOL_WHITE, x, cy + TILE_SIZE);
}

static void draw_menu()
{
	MenuCtx* ctx = menu_ctx;
	int vscreen_width  = display_params->vscreen_width;
	int vscreen_height = display_params->vscreen_height;
	int selected_item  = ctx->stack[ctx->stack_size - 1].selected_item;
	int i;

	//Center of the main area of the menu in tiles
	int cx = (vscreen_width / TILE_SIZE) / 2;
	int cy = menu_center_tile_y();

	//Draw menu frame
	if (ctx->show_frame) {
		//Frame size and position in tiles
		int tw = 28;
		int th = 18;
		int tx = cx - (tw / 2);
		int ty = cy - (th / 2);

		int w = tw * TILE_SIZE;
		int h = th * TILE_SIZE;
		int x = tx * TILE_SIZE;
		int y = ty * TILE_SIZE;

		draw_sprite_stretch(SPR_BG_BLACK, x, y, w, h);
	}

	//Draw logo
	if (ctx->show_logo) {
		int spr, logo_width, x, y;

		if (vscreen_width <= 320 || vscreen_height <= 224) {
			spr = SPR_LOGO_SMALL;
			logo_width = LOGO_WIDTH_SMALL;
		} else {
			spr = SPR_LOGO_LARGE;
			logo_width = LOGO_WIDTH_LARGE;
		}

		x = (vscreen_width - logo_width) / 2 + 4;
		y = (vscreen_height <= 192) ? 0 : 16;

		draw_sprite(spr, x, y, 0);
	}

	//Draw menu display name
	if (ctx->display_name[0] != '\0' && !ctx->level_selected) {
		//Text position in tiles
		int tx = cx - 10;
		int ty = (vscreen_height <= 192) ? 2 : 3;

		int x = tx * TILE_SIZE;
		int y = ty * TILE_SIZE;
		int w = 20;
		int h = (vscreen_height <= 192) ? 3 : 5;

		if (vscreen_width <= 256) {
			bool center_bar = true;

			//If the virtual screen (vscreen) is 256 pixels wide or less,
			//center the name bar only if there is no selectable item at
			//the top-left corner
			for (i = 0; i < ctx->num_items; i++) {
				if (ctx->items[i].align == ALIGN_TOPLEFT) {
					center_bar = false;
				}
			}

			w = center_bar ? 14 : 16;
			tx = cx - 7;
			x = tx * TILE_SIZE;
		}

		draw_menu_border(x - 16, 8, w + 4, h, false, false);
		draw_text(ctx->display_name, TXTCOL_WHITE, x, y);
	}

	//Draw menu text
	if (ctx->text[0] != '\0') {
		//Text position in tiles
		int tx = cx - (ctx->text_width  / 2) + ctx->text_offset_x;
		int ty = cy - (ctx->text_height / 2) + ctx->text_offset_y;

		int x = tx * TILE_SIZE;
		int y = ty * TILE_SIZE;
		int w = ctx->text_width;
		int h = ctx->text_height;

		if (ctx->text_border) {
			draw_menu_border(x - 16, y - 16, w + 4, h + 4, false, false);
		}

		draw_text(ctx->text, TXTCOL_WHITE, x, y);

		if (ctx->stack[ctx->stack_size - 1].type == MENU_ERROR) {
			draw_sprite(SPR_ERROR, x, y, 0);
		}
	}

	//Draw menu items
	for (i = 0; i < ctx->num_items; i++) {
		if (selected_item != i) {
			if (!ctx->level_selected) {
				draw_menu_item(&ctx->items[i], false);
			}
		} else if (!ctx->level_selected || !flicker_show) {
			draw_menu_item(&ctx->items[i], ctx->use_cursor);
		}
	}
}

static void menu_value_to_string(MenuItem* item, char* str, int* len)
{
	int type = item->value_type;
	int value = item->value;

	if (type == VALUE_INT1 || type == VALUE_INT3) {
		int num_digits = (type == VALUE_INT1) ? 1 : 3;
		int i;

		//Convert digits to ASCII string
		for (i = num_digits - 1; i >= 0; i--) {
			str[i] = (value % 10) + '0';
			value /= 10;
		}

		*len = num_digits;
	} else if (type == VALUE_ON_OFF) {
		if (value == 0) { //Off
			str[0] = 'O';
			str[1] = 'F';
			str[2] = 'F';

			*len = 3;
		} else { //On
			str[0] = 'O';
			str[1] = 'N';

			*len = 2;
		}

	} else if (type == VALUE_AUTO_MANUAL) {
		if (value == 0) { //Manual
			str[0] = 'M';
			str[1] = 'A';
			str[2] = 'N';
			str[3] = 'U';
			str[4] = 'A';
			str[5] = 'L';

			*len = 6;
		} else { //Auto
			str[0] = 'A';
			str[1] = 'U';
			str[2] = 'T';
			str[3] = 'O';

			*len = 4;
		}
	}

	str[*len] = '\0';
}

static void draw_menu_item(MenuItem* item, bool selected)
{
	int x, y;
	int w = item->width;
	int h = item->height;

	if (item->hidden) return;

	x = menu_item_x(item);
	y = menu_item_y(item);

	draw_menu_border(x, y, w, h, selected, item->disabled);

	//Draw item caption
	if (item->caption[0] != '\0') {
		int xoffs = TILE_SIZE;
		int yoffs = TILE_SIZE * (item->height / 2);
		int color;

		if (item->disabled) {
			color = TXTCOL_GRAY;
		} else if (selected) {
			color = TXTCOL_GREEN;
		} else {
			color = TXTCOL_WHITE;
		}

		draw_text(item->caption, color, x + xoffs, y + yoffs);
	}

	//Draw item value
	if (item->value_type != VALUE_NONE) {
		char value[16];
		int len = 0;
		int xoffs;
		int yoffs;
		int color;

		menu_value_to_string(item, value, &len);

		xoffs = ((w - 1) * TILE_SIZE) - (len * TILE_SIZE);
		yoffs = TILE_SIZE * (item->height / 2);

		if (item->disabled) {
			color = TXTCOL_GRAY;
		} else if (selected) {
			color = TXTCOL_GREEN;
		} else {
			color = TXTCOL_WHITE;
		}

		draw_text(value, color, x + xoffs, y + yoffs);
	}

	//Draw item icon
	if (item->icon_sprite != SPR_NULL) {
		int spr = item->icon_sprite;
		if (selected) spr++;

		x = menu_item_x(item) + TILE_SIZE;
		y = menu_item_y(item) + TILE_SIZE;

		draw_sprite(spr, x, y, 0);
	}
}

static void draw_menu_border(int x, int y, int width, int height,
		bool selected, bool disabled)
{
	int i, j;
	int spr;

	for (i = 0; i < width; i++) {
		for (j = 0; j < height; j++) {
			bool hflip, vflip;

			if (i == 0) {
				if (j == 0) {
					spr = SPR_MENU_BORDER_TOPLEFT;
					hflip = false;
					vflip = false;
				} else if (j == height - 1) {
					spr = SPR_MENU_BORDER_TOPLEFT;
					hflip = false;
					vflip = true;
				} else {
					spr = SPR_MENU_BORDER_LEFT;
					hflip = false;
					vflip = false;
				}
			} else if (i == width - 1) {
				if (j == 0) {
					spr = SPR_MENU_BORDER_TOPLEFT;
					hflip = true;
					vflip = false;
				} else if (j == height - 1) {
					spr = SPR_MENU_BORDER_TOPLEFT;
					hflip = true;
					vflip = true;
				} else {
					spr = SPR_MENU_BORDER_LEFT;
					hflip = true;
					vflip = false;
				}
			} else {
				if (j == 0) {
					spr = SPR_MENU_BORDER_TOP;
					hflip = false;
					vflip = false;
				} else if (j == height - 1) {
					spr = SPR_MENU_BORDER_TOP;
					hflip = false;
					vflip = true;
				} else {
					spr = SPR_BG_BLACK;
					hflip = false;
					vflip = false;
				}
			}

			if (spr != SPR_BG_BLACK) {
				if (disabled) {
					spr += 2;
				} else if (selected) {
					spr++;
				}
			}

			draw_sprite_flip(spr, x + i * 8, y + j * 8, 0, hflip, vflip);
		}
	}
}

//------------------------------------------------------------------------------

//Draws a texture
static void draw_texture(Texture2D texture, Rectangle src, Rectangle dst,
		bool hflip, bool vflip, int alpha)
{
	//This function has been adapted from raylib's DrawTexturePro()

	if (texture.id > 0) {
		float width  = (float)texture.width;
		float height = (float)texture.height;

		float left   = dst.x;
		float right  = left + dst.width;
		float top    = dst.y;
		float bottom = top + dst.height;

		float tx;
		float ty;

		if (vflip) {
			src.height *= -1;
			src.y -= src.height;
		}

		rlSetTexture(texture.id);
		rlBegin(RL_QUADS);

		rlColor4ub(255, 255, 255, alpha);
		rlNormal3f(0.0f, 0.0f, 1.0f); //Normal vector pointing towards the viewer

		//Top-left corner
		tx = (src.x + (hflip ? src.width : 0)) / width;
		ty = src.y / height;
		rlTexCoord2f(tx, ty);
		rlVertex2f(left, top);

		//Bottom-left corner
		tx = (src.x + (hflip ? src.width : 0)) / width;
		ty = (src.y + src.height) / height;
		rlTexCoord2f(tx, ty);
		rlVertex2f(left, bottom);

		//Bottom-right corner
		tx = (src.x + (hflip ? 0 : src.width)) / width;
		ty = (src.y + src.height) / height;
		rlTexCoord2f(tx, ty);
		rlVertex2f(right, bottom);

		//Top-right corner
		tx = (src.x + (hflip ? 0 : src.width)) / width;
		ty = src.y / height;
		rlTexCoord2f(tx, ty);
		rlVertex2f(right, top);

		rlEnd();
		rlSetTexture(0);
	}
}

//Draws a region of the image containing the game's graphics
static void draw_gfx(Rectangle src, Rectangle dst, bool hflip, bool vflip, int alpha)
{
	dst.x -= draw_offset_x;
	dst.y -= draw_offset_y;

	//Skip drawing what is outside the screen
	if (dst.x < -dst.width  || dst.x > draw_max_x) return;
	if (dst.y < -dst.height || dst.y > draw_max_y) return;

	draw_texture(gfx, src, dst, hflip, vflip, alpha);
}

static void draw_sprite_flip(int spr, int dx, int dy, int frame, bool hflip, bool vflip)
{
	int w  = data_sprites[spr * 4 + 2];
	int h  = data_sprites[spr * 4 + 3];
	int sx = data_sprites[spr * 4 + 0] + (frame * w);
	int sy = data_sprites[spr * 4 + 1];

	Rectangle src;
	Rectangle dst;

	src.x = sx;
	src.y = sy;
	src.width  = w;
	src.height = h;

	dst.x = dx;
	dst.y = dy;
	dst.width  = w;
	dst.height = h;

	draw_gfx(src, dst, hflip, vflip, 255);
}

static void draw_sprite(int spr, int dx, int dy, int frame)
{
	draw_sprite_flip(spr, dx, dy, frame, false, false);
}

static void draw_sprite_stretch(int spr, int dx, int dy, int w, int h)
{
	int sx = data_sprites[spr * 4 + 0];
	int sy = data_sprites[spr * 4 + 1];
	int sw = data_sprites[spr * 4 + 2];
	int sh = data_sprites[spr * 4 + 3];

	Rectangle src;
	Rectangle dst;

	src.x = sx;
	src.y = sy;
	src.width  = sw;
	src.height = sh;

	dst.x = dx;
	dst.y = dy;
	dst.width  = w;
	dst.height = h;

	draw_gfx(src, dst, false, false, 255);
}

//Draws a single character from the character set
static void draw_char(char c, int color, int x, int y)
{
	int spr;
	int sx;
	int sy;

	Rectangle src;
	Rectangle dst;

	switch (color) {
		case TXTCOL_GREEN: spr = SPR_CHARSET_GREEN; break;
		case TXTCOL_GRAY:  spr = SPR_CHARSET_GRAY;  break;
		default:           spr = SPR_CHARSET_WHITE; break;
	}

	c -= ' ';
	sx = ((c % 16) * 8) + data_sprites[spr * 4 + 0];
	sy = ((c / 16) * 8) + data_sprites[spr * 4 + 1];

	src.x = sx;
	src.y = sy;
	src.width  = 8;
	src.height = 8;

	dst.x = x;
	dst.y = y;
	dst.width  = 8;
	dst.height = 8;

	draw_gfx(src, dst, false, false, 255);
}

static void draw_digits(int value, int width, int x, int y)
{
	char digits[12];
	int num_digits = 0;
	int i;

	//Convert value to decimal digits
	if (value <= 0) {
		digits[0] = 0;
		num_digits = 1;
	} else {
		while (value > 0) {
			if (num_digits >= 12) break;

			digits[num_digits] = value % 10;
			value /= 10;
			num_digits++;
		}
	}

	//Pad with leading zeros
	while (num_digits < width) {
		if (num_digits >= 12) break;

		digits[num_digits] = 0;
		num_digits++;
	}

	for (i = num_digits - 1; i >= 0; i--) {
		draw_char(digits[i] + '0', TXTCOL_WHITE, x, y);
		x += 8;
	}
}

//The character 0x1B (which corresponds to ASCII Escape) is used by this
//method to switch between white and green characters
//
//The parameter "color" specifies the initial color: TXTCOL_WHITE,
//TXTCOL_GREEN, or TXTCOL_GRAY
//
//The newline (\n) character also reverts to the initial color
static void draw_text(const char* text, int color, int x, int y)
{
	int len = strlen(text);
	int initial_color = color;
	int dx = x;
	int dy = y;
	int i;

	for (i = 0; i < len; i++) {
		char c = text[i];

		if (c == 0x1B) {
			color = (color == TXTCOL_GREEN) ? TXTCOL_WHITE : TXTCOL_GREEN;
		} else if (c == '\n') {
			dy += 8;
			dx = x;
			color = initial_color;
		} else {
			draw_char(c, color, dx, dy);
			dx += 8;
		}
	}
}

//------------------------------------------------------------------------------

static void draw_touch_buttons(int input_state)
{
	int win_width  = display_params->win_width;
	int win_height = display_params->win_height;
	int scale = display_params->scale;

	Rectangle src;
	Rectangle dst;
	int spr;

	if (!config->show_touch_controls || !config->touch_buttons_enabled) return;

	//Size of the buttons
	src.width  = TOUCH_BUTTON_WIDTH;
	src.height = TOUCH_BUTTON_HEIGHT;
	dst.width  = src.width  * scale;
	dst.height = src.height * scale;

	//Draw left button
	spr   = (input_state & INPUT_LEFT) ? SPR_TOUCH_LEFT_HELD : SPR_TOUCH_LEFT;
	src.x = data_sprites[spr * 4 + 0];
	src.y = data_sprites[spr * 4 + 1];
	dst.x = TOUCH_LEFT_X;
	dst.y = win_height - (TOUCH_LEFT_OFFSET_Y * scale);
	draw_gfx(src, dst, false, false, TOUCH_BUTTON_OPACITY);

	//Draw right button
	spr   = (input_state & INPUT_RIGHT) ? SPR_TOUCH_RIGHT_HELD : SPR_TOUCH_RIGHT;
	src.x = data_sprites[spr * 4 + 0];
	src.y = data_sprites[spr * 4 + 1];
	dst.x = TOUCH_RIGHT_X * scale;
	dst.y = win_height - (TOUCH_RIGHT_OFFSET_Y * scale);
	draw_gfx(src, dst, false, false, TOUCH_BUTTON_OPACITY);

	//Draw jump button
	spr   = (input_state & INPUT_JUMP) ? SPR_TOUCH_JUMP_HELD : SPR_TOUCH_JUMP;
	src.x = data_sprites[spr * 4 + 0];
	src.y = data_sprites[spr * 4 + 1];
	dst.x = win_width  - (TOUCH_JUMP_OFFSET_X * scale);
	dst.y = win_height - (TOUCH_JUMP_OFFSET_Y * scale);
	draw_gfx(src, dst, false, false, TOUCH_BUTTON_OPACITY);
}

static void draw_scanlines()
{
	int vscreen_width  = display_params->vscreen_width;
	int vscreen_height = display_params->vscreen_height;
	int scale = display_params->scale;
	int offset_x = (display_params->win_width  - (vscreen_width  * scale)) / 2;
	int offset_y = (display_params->win_height - (vscreen_height * scale)) / 2;
	int line;

	if (!config->scanlines_enabled || scale < 2) return;
	
	for (line = 0; line < vscreen_height * scale; line += scale) {
		int dy = line + (scale - 1);
		int dw = vscreen_width * scale;
		int sx = data_sprites[SPR_SCANLINE * 4 + 0];
		int sy = data_sprites[SPR_SCANLINE * 4 + 1];

		Rectangle src;
		Rectangle dst;

		src.x = sx;
		src.y = sy;
		src.width  = 8;
		src.height = 1;

		dst.x = offset_x;
		dst.y = offset_y + dy;
		dst.width  = dw;
		dst.height = 1;

		draw_gfx(src, dst, false, false, 127);
	}
}

