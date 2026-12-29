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
 * play.c
 *
 * Description:
 * Implementation of gameplay logic
 *
 */

//------------------------------------------------------------------------------

#include "defs.h"

#include <stdbool.h>

//------------------------------------------------------------------------------

//From audio.c
void audio_stop_sfx(int id);
void audio_play_sfx(int id);

//From data.c
extern const int data_gush_move_pattern_1[];
extern const int data_gush_move_pattern_2[];

//------------------------------------------------------------------------------

static DisplayParams* display_params;
static PlayCtx ctx; //Gameplay context

static bool ignore_user_input;
static bool input_left,  old_input_left;
static bool input_right, old_input_right;
static bool input_jump,  old_input_jump;
static int  jump_timeout;

//------------------------------------------------------------------------------

//Function prototypes
static void position_camera();
static void set_animation(int anim, bool running, bool loop, bool reverse,
	int num_frames, int delay);
static void start_animation(int anim);
static void add_crack_particles(int x, int y);
static void move_bus_to_end();
static void show_player_in_bus();
static void start_score_count();
static void begin_update();
static void update_remaining_time();
static void update_score_count();
static void move_objects();
static void handle_car_thrown_peel();
static void move_player();
static void handle_solids();
static void handle_passageways();
static void handle_player_interactions();
static void handle_triggers();
static void do_player_state_specifics();
static void handle_fall_sound();
static void handle_respawn();
static void handle_player_state_change();
static void move_camera();
static void keep_player_within_limits();
static void handle_player_animation_change();
static void update_animations();
static void move_push_arrow();
static void position_light_pole();
static void update_sequence();

//------------------------------------------------------------------------------

PlayCtx* play_init(DisplayParams* dp)
{
	display_params = dp;

	return &ctx;
}

void play_clear()
{
	int i;

	ignore_user_input = true;
	input_left = false;
	input_right = false;
	input_jump = false;
	jump_timeout = 0;

	//Note that these properties of PlayCtx are not cleared by this function:
	//difficulty, level_num, and score

	ctx.time_running = false;
	ctx.time_up = false;
	ctx.goal_reached = false;
	ctx.counting_score = false;
	ctx.can_pause = false;
	ctx.last_level = false;
	ctx.ending = false;

	ctx.time = 90;

	ctx.passageway_opened_exits = 0;

	ctx.cur_passageway = -1;
	ctx.hit_spring = -1;

	ctx.crate_push_remaining = SECS_07;
	ctx.next_trigger = 0;

	ctx.next_coin_spark = 0;
	ctx.next_crack_particle = 0;

	ctx.sequence_delay = 0;
	ctx.sequence_step = 0;
	ctx.skip_initial_sequence = false;
	ctx.wipe_in = false;
	ctx.wipe_out = false;
	ctx.player_reached_flagman = false;
	ctx.hen_reached_flagman = false;
	ctx.bus_reached_flagman = false;

	ctx.camera.x = 0;
	ctx.camera.y = 0;
	ctx.camera.xvel = 0;
	ctx.camera.yvel = 0;
	ctx.camera.follow_player = false;
	ctx.camera.fixed_at_leftmost = false;
	ctx.camera.fixed_at_rightmost = false;

	ctx.player.x = MAKE_FIXED(96);
	ctx.player.y = MAKE_FIXED(204);
	ctx.player.xvel = 0;
	ctx.player.yvel = 0;
	ctx.player.state = PLAYER_STATE_NORMAL;
	ctx.player.anim_type = PLAYER_ANIM_STAND;
	ctx.player.fell = false;
	ctx.player.on_floor = false;
	ctx.player.old_x = MAKE_FIXED(96);
	ctx.player.old_y = MAKE_FIXED(200);
	ctx.player.old_state = -1;
	ctx.player.old_anim_type = PLAYER_ANIM_STAND;
	handle_player_state_change();

	ctx.bus.x = MAKE_FIXED(24);
	ctx.bus.xvel = 0;
	ctx.bus.acc = 0;
	ctx.bus.num_rear_characters = 0;
	ctx.bus.front_character = BUS_FRONT_CHAR_NONE;

	ctx.grabbed_rope.index = -1;

	ctx.passing_car.x = 0;
	ctx.hen.x = 0;

	set_animation(ANIM_PLAYER, true, true, false, 1, SECS_01);
	set_animation(ANIM_COINS, true, true, false, 3, SECS_01);
	set_animation(ANIM_GUSHES, true, true, false, 3, SECS_005);
	set_animation(ANIM_HIT_SPRING, false, false, false, 6, SECS_005);
	set_animation(ANIM_CRACK_PARTICLES, true, true, false, 2, SECS_01);
	set_animation(ANIM_BUS_WHEELS, false, true, false, 3, SECS_01);
	set_animation(ANIM_BUS_DOOR_REAR, false, false, false, 4, SECS_01);
	set_animation(ANIM_BUS_DOOR_FRONT, false, false, false, 4, SECS_01);
	set_animation(ANIM_CAR_WHEELS, false, true, false, 2, SECS_005);
	set_animation(ANIM_HEN, false, true, false, 4, SECS_005);

	for (i = 0; i < MAX_COIN_SPARKS; i++) {
		set_animation(ANIM_COIN_SPARKS + i, false, false, false, 4, SECS_005);
	}
	for (i = 0; i < MAX_CUTSCENE_OBJECTS; i++) {
		set_animation(ANIM_CUTSCENE_OBJECTS + i, false, false, false, 1, 0);
	}

	ctx.num_coins = 0;
	ctx.num_banana_peels = 0;
	ctx.num_gushes = 0;

	for (i = 0; i < MAX_PUSHABLE_CRATES; i++) {
		ctx.pushable_crates[i].x = 0;
		ctx.pushable_crates[i].pushed = false;
		ctx.pushable_crates[i].show_arrow = false;
	}

	for (i = 0; i < MAX_CUTSCENE_OBJECTS; i++) {
		ctx.cutscene_objects[i].type = COBJ_NONE;
		ctx.cutscene_objects[i].x = 0;
		ctx.cutscene_objects[i].y = 0;
		ctx.cutscene_objects[i].xvel = 0;
		ctx.cutscene_objects[i].yvel = 0;
		ctx.cutscene_objects[i].acc = 0;
		ctx.cutscene_objects[i].grav = 0;
	}

	ctx.push_arrow.xoffs = 0;
	ctx.push_arrow.xvel = 0;
	ctx.push_arrow.delay = SECS_1;

	for (i = 0; i < MAX_MOVING_PEELS; i++) {
		ctx.moving_peels[i].x = 0;
	}

	for (i = 0; i < MAX_COIN_SPARKS; i++) {
		ctx.coin_sparks[i].x = 0;
	}

	for (i = 0; i < MAX_CRACK_PARTICLES; i++) {
		ctx.crack_particles[i].x = 0;
	}

	ctx.num_level_columns = 0;
	ctx.level_size_pixels = 0;
	ctx.sky_color = 0;
	ctx.bgm = 0;
	ctx.goal_scene = 0;
	ctx.num_overhead_signs = 0;
	ctx.num_parked_vehicles = 0;
	ctx.num_ropes = 0;
	ctx.num_springs = 0;
	ctx.num_respawn_points = 0;
	ctx.num_solids = 0;

	for (i = 0; i < MAX_BUS_STOP_SIGNS; i++) {
		ctx.bus_stop_signs[i].x = 0;
	}

	for (i = 0; i < MAX_LEVEL_COLUMNS; i++) {
		ctx.level_columns[i].hole_type = HOLE_NONE;
		ctx.level_columns[i].num_crates = 0;
		ctx.level_columns[i].has_hydrant = false;
		ctx.level_columns[i].has_rope = false;
	}

	for (i = 0; i < MAX_PASSAGEWAYS; i++) {
		ctx.passageways[i].x = 0;
	}

	for (i = 0; i < MAX_TRIGGERS; i++) {
		ctx.triggers[i].x = 0;
	}
}

void play_set_input(int input_state)
{
	if (ignore_user_input) return;

	old_input_left  = input_left;
	old_input_right = input_right;
	old_input_jump  = input_jump;

	input_left  = (input_state & INPUT_LEFT)  > 0;
	input_right = (input_state & INPUT_RIGHT) > 0;
	input_jump  = (input_state & INPUT_JUMP)  > 0;

	if (input_jump && !old_input_jump) {
		jump_timeout = JUMP_TIMEOUT;
	}
}

void play_update()
{
	begin_update();
	update_remaining_time();
	update_score_count();
	move_objects();
	handle_car_thrown_peel();
	move_player();
	handle_solids();
	handle_passageways();
	handle_player_interactions();
	handle_triggers();
	do_player_state_specifics();
	handle_fall_sound();
	handle_respawn();
	handle_player_state_change();
	move_camera();
	keep_player_within_limits();
	handle_player_animation_change();
	update_animations();
	move_push_arrow();
	position_light_pole();
	update_sequence();
}

void play_adapt_to_screen_size()
{
	PlayCamera* cam = &ctx.camera;
	int vscreen_width = display_params->vscreen_width;

	cam->xmin = 0;
	cam->xmax = ctx.level_size_pixels - vscreen_width;
	cam->follow_player_min_x = 64;
	cam->follow_player_max_x = vscreen_width / 2;

	if (vscreen_width <= 256) {
		cam->follow_player_min_x  = 32;
		cam->follow_player_max_x -= 64;
		cam->xmin = 40;
	} else if (vscreen_width <= 320) {
		cam->follow_player_min_x  = 32;
		cam->follow_player_max_x -= 56;
		cam->xmin = 40;
	}

	position_camera();
}

//------------------------------------------------------------------------------

static void position_camera()
{
	PlayCamera* cam = &ctx.camera;
	int cam_x = FIXED_TO_INT(cam->x);

	if (cam->follow_player) {
		if (cam->xvel == 0) {
			int pl_x = FIXED_TO_INT(ctx.player.x);
			int right_limit = pl_x - cam->follow_player_max_x;
			int left_limit  = pl_x - cam->follow_player_min_x;

			if (cam_x < right_limit) {
				//Move right
				cam->x = MAKE_FIXED(right_limit);
			} else if (cam_x > left_limit) {
				//Move left
				cam->x = MAKE_FIXED(left_limit);
			}
		}

		if (cam->yvel == 0) {
			int pl_y = FIXED_TO_INT(ctx.player.y);

			//This is not the final Y position of the camera, as the camera's
			//vertical movement is ignored if it is over the floor and the
			//virtual screen (vscreen) is high enough
			if (pl_y < 104) {
				cam->y = MAKE_FIXED(pl_y - 104);
			}
		}
	}

	cam_x = FIXED_TO_INT(cam->x);

	//Keep the camera within the level boundaries
	if (cam->fixed_at_rightmost || cam_x > cam->xmax) {
		cam->x = MAKE_FIXED(cam->xmax);
		cam->xvel = 0;
	}
	if (cam->fixed_at_leftmost || cam_x < cam->xmin) {
		cam->x = MAKE_FIXED(cam->xmin);
		cam->xvel = 0;
	}
}

static void set_animation(int anim, bool running, bool loop, bool reverse,
	int num_frames, int delay)
{
	Anim* a = &ctx.anims[anim];

	a->running = running;
	a->loop = loop;
	a->reverse = reverse;
	a->num_frames = num_frames;
	a->frame = reverse ? num_frames - 1 : 0;
	a->delay = delay;
	a->max_delay = delay;
}

static void start_animation(int anim)
{
	Anim* a = &ctx.anims[anim];

	a->running = true;
	a->delay = a->max_delay;
	a->frame = a->reverse ? a->num_frames - 1 : 0;
}

static void add_crack_particles(int x, int y)
{
	ctx.crack_particles[ctx.next_crack_particle].x = MAKE_FIXED(x);
	ctx.crack_particles[ctx.next_crack_particle].y = MAKE_FIXED(y);
	ctx.crack_particles[ctx.next_crack_particle].xvel = -PXS_15;
	ctx.crack_particles[ctx.next_crack_particle].yvel = -PXS_120;
	ctx.crack_particles[ctx.next_crack_particle].grav =  PXSS_198;
	ctx.next_crack_particle++;
	ctx.next_crack_particle %= MAX_CRACK_PARTICLES;

	ctx.crack_particles[ctx.next_crack_particle].x = MAKE_FIXED(x);
	ctx.crack_particles[ctx.next_crack_particle].y = MAKE_FIXED(y);
	ctx.crack_particles[ctx.next_crack_particle].xvel = -PXS_6;
	ctx.crack_particles[ctx.next_crack_particle].yvel = -PXS_192;
	ctx.crack_particles[ctx.next_crack_particle].grav =  PXSS_198;
	ctx.next_crack_particle++;
	ctx.next_crack_particle %= MAX_CRACK_PARTICLES;

	ctx.crack_particles[ctx.next_crack_particle].x = MAKE_FIXED(x);
	ctx.crack_particles[ctx.next_crack_particle].y = MAKE_FIXED(y);
	ctx.crack_particles[ctx.next_crack_particle].xvel =  PXS_15;
	ctx.crack_particles[ctx.next_crack_particle].yvel = -PXS_120;
	ctx.crack_particles[ctx.next_crack_particle].grav =  PXSS_198;
	ctx.next_crack_particle++;
	ctx.next_crack_particle %= MAX_CRACK_PARTICLES;

	ctx.crack_particles[ctx.next_crack_particle].x = MAKE_FIXED(x);
	ctx.crack_particles[ctx.next_crack_particle].y = MAKE_FIXED(y);
	ctx.crack_particles[ctx.next_crack_particle].xvel =  PXS_6;
	ctx.crack_particles[ctx.next_crack_particle].yvel = -PXS_192;
	ctx.crack_particles[ctx.next_crack_particle].grav =  PXSS_198;
	ctx.next_crack_particle++;
	ctx.next_crack_particle %= MAX_CRACK_PARTICLES;
}

//Moves the bus to the end of the level
static void move_bus_to_end()
{
	int x = (ctx.level_size_pixels - 456);

	//Nothing to do if the bus is already at the end
	if (x <= FIXED_TO_INT(ctx.bus.x)) return;

	ctx.bus.x = MAKE_FIXED(x);
	ctx.bus.acc = 0;
	ctx.bus.xvel = 0;

	//Ensure the rear door is closed
	ctx.anims[ANIM_BUS_DOOR_REAR].running = false;
	ctx.anims[ANIM_BUS_DOOR_REAR].frame = 0;
	ctx.anims[ANIM_BUS_DOOR_REAR].reverse = false;

	//Ensure the front door is open
	ctx.anims[ANIM_BUS_DOOR_FRONT].running = false;
	ctx.anims[ANIM_BUS_DOOR_FRONT].frame = 3;
	ctx.anims[ANIM_BUS_DOOR_FRONT].reverse = true;

	//Set the bus route sign to the one corresponding to the next level
	ctx.bus.route_sign++;

	//If it is the last level, use the finish (checkered flag) sign
	if (ctx.last_level) {
		ctx.bus.route_sign = 0;
	}
}

static void show_player_in_bus()
{
	CutsceneObject* cutscene_player = &ctx.cutscene_objects[0];

	cutscene_player->type = COBJ_NONE;
	ctx.player.state = PLAYER_STATE_INACTIVE;
	ctx.bus.front_character = BUS_FRONT_CHAR_PLAYER;
}

static void start_score_count()
{
	ctx.counting_score = true;
	ctx.time_delay = SECS_01;
}

//------------------------------------------------------------------------------

//Begins the update
static void begin_update()
{
	Player* pl = &ctx.player;

	pl->old_x = pl->x;
	pl->old_y = pl->y;
	pl->old_state = pl->state;
	pl->old_anim_type = pl->anim_type;
	pl->on_floor = false;

	if (jump_timeout > 0) {
		jump_timeout--;
	}
}

//Updates the remaining time and acts if the time has run out
static void update_remaining_time()
{
	if (!ctx.time_running) return;

	ctx.time_delay--;
	if (ctx.time_delay > 0) return;

	ctx.time_delay = SECS_1;
	ctx.time--;

	if (ctx.time <= 10 && ctx.time >= 0) {
		audio_play_sfx(SFX_TIME);
	}

	if (ctx.time < 0) {
		ctx.time = 0;
		ctx.time_running = false;
		ctx.time_up = true;
	}
}

//Does the score counting from the remaining time after the level's goal is
//reached
static void update_score_count()
{
	if (!ctx.counting_score) return;

	if (ctx.time <= 0) {
		ctx.time = 0;
		ctx.counting_score = false;

		return;
	}

	ctx.time_delay--;
	if (ctx.time_delay > 0) return;

	ctx.time_delay = SECS_01;
	ctx.time--;
	ctx.score += 10;
	audio_play_sfx(SFX_SCORE);
}

//Updates the positions of most game objects, not including the player
//character and the camera
static void move_objects()
{
	int i;

	//Bus
	ctx.bus.xvel += ctx.bus.acc;
	ctx.bus.x += ctx.bus.xvel;

	//Moving banana peels
	for (i = 0; i < MAX_MOVING_PEELS; i++) {
		MovingPeel* peel = &ctx.moving_peels[i];

		//If there is no moving peel, skip
		if (peel->x <= 0) continue;

		peel->yvel += peel->grav;
		peel->x += peel->xvel;
		peel->y += peel->yvel;

		//Deactivate the peel when it gets too far downwards
		if (FIXED_TO_INT(peel->y) >= 400) {
			peel->x = 0;
		}

		//Stop the peel when it hits the destination Y position and add
		//a non-moving peel to the banana_peels[] array
		if (FIXED_TO_INT(peel->y) >= peel->ydest) {
			//Stop the moving peel
			peel->x = 0;

			//Add a peel to ctx.banana_peels
			ctx.banana_peels[ctx.num_banana_peels].x = peel->xdest;
			ctx.banana_peels[ctx.num_banana_peels].y = peel->ydest;
			ctx.num_banana_peels++;
		}
	}

	//Gushes
	for (i = 0; i < ctx.num_gushes; i++) {
		Gush* gush = &ctx.gushes[i];
		int y;
		int ydest;
		bool moving_up;

		//Skip inexistent gushes
		if (gush->x <= 0) continue;

		//Skip gush cracks
		if (gush->is_crack) continue;

		gush->y += gush->yvel;

		y = FIXED_TO_INT(gush->y);
		ydest = gush->ydest;
		moving_up = (gush->yvel < 0);

		//Check if we need to advance to the next position of the gush movement
		//pattern
		if ((moving_up && y <= ydest) || (!moving_up && y >= ydest)) {
			int pos = gush->move_pattern_pos + 2;

			//Next pattern position
			if (gush->move_pattern[pos] == 0) {
				//If we have reached the end of the pattern, restart it
				pos = 0;
			}

			gush->y = MAKE_FIXED(ydest);
			gush->yvel  = gush->move_pattern[pos];
			gush->ydest = gush->move_pattern[pos + 1];
			gush->move_pattern_pos = pos;
		}
	}

	//Grabbed rope
	if (ctx.grabbed_rope.index >= 0) {
		int x;

		ctx.grabbed_rope.x += ctx.grabbed_rope.xvel;
		x = FIXED_TO_INT(ctx.grabbed_rope.x);

		if (x >= ctx.grabbed_rope.xmax) {
			ctx.grabbed_rope.x = MAKE_FIXED(ctx.grabbed_rope.xmax);
			ctx.grabbed_rope.xvel = -PXS_192;
		} else if (x <= ctx.grabbed_rope.xmin) {
			ctx.grabbed_rope.x = MAKE_FIXED(ctx.grabbed_rope.xmin);
			ctx.grabbed_rope.index = -1;
		}
	}

	//Pushable crates
	for (i = 0; i < MAX_PUSHABLE_CRATES; i++) {
		PushableCrate* crate = &ctx.pushable_crates[i];

		if (crate->x > 0 && crate->pushed) {
			crate->x += PXS_72;

			if (FIXED_TO_INT(crate->x) >= crate->xmax) {
				crate->x = MAKE_FIXED(crate->xmax);
			}
		}
	}

	//Passing car
	if (ctx.passing_car.x > 0) {
		ctx.passing_car.x += ctx.passing_car.xvel;

		if (FIXED_TO_INT(ctx.passing_car.x) >= FIXED_TO_INT(ctx.camera.x) + VSCREEN_MAX_WIDTH + 64) {
			ctx.passing_car.x = 0;
		}
	}

	//Hen
	if (ctx.hen.x > 0) {
		ctx.hen.xvel += ctx.hen.acc;
		ctx.hen.x += ctx.hen.xvel;

		if (FIXED_TO_INT(ctx.hen.x) > FIXED_TO_INT(ctx.camera.x) + VSCREEN_MAX_WIDTH + 64) {
			ctx.hen.x = 0;
		}
	}

	//Crack particles
	for (i = 0; i < MAX_CRACK_PARTICLES; i++) {
		CrackParticle* ptcl = &ctx.crack_particles[i];

		//Skip inexistent particles
		if (ptcl->x <= 0) continue;

		ptcl->yvel += ptcl->grav;
		ptcl->x += ptcl->xvel;
		ptcl->y += ptcl->yvel;

		//Deactivate particle when it gets too far downwards
		if (FIXED_TO_INT(ptcl->y) >= 400) {
			ptcl->x = 0;
		}
	}

	//Cutscene objects
	for (i = 0; i < MAX_CUTSCENE_OBJECTS; i++) {
		CutsceneObject* cobj = &ctx.cutscene_objects[i];

		//Skip inexistent cutscene objects
		if (cobj->type == COBJ_NONE) continue;

		cobj->xvel += cobj->acc;
		cobj->yvel += cobj->grav;
		cobj->x += cobj->xvel;
		cobj->y += cobj->yvel;
	}
}

//Acts if the passing car has reached the X position at which it throws a
//banana peel
static void handle_car_thrown_peel()
{
	MovingPeel* peel = &ctx.moving_peels[MOVING_PEEL_THROWN];
	int peel_x;

	if (ctx.passing_car.x <= 0 || ctx.passing_car.threw_peel) return;
	if (FIXED_TO_INT(ctx.passing_car.x) < ctx.passing_car.peel_throw_x) return;

	peel_x = ctx.passing_car.peel_throw_x + 90;

	peel->x = MAKE_FIXED(peel_x);
	peel->y = MAKE_FIXED(200);
	peel->xvel = PXS_144;
	peel->yvel = -PXS_12;
	peel->grav = PXSS_504;
	peel->xdest = peel_x + 70;
	peel->ydest = 256;

	ctx.passing_car.threw_peel = true;
}

//Updates the position of the player character (without taking solids into
//account, as solids are handled by handle_solids())
static void move_player()
{
	Player* pl = &ctx.player;

	if (pl->state == PLAYER_STATE_INACTIVE) return;

	//Deceleration and acceleration
	if (pl->xvel > 0 && pl->acc <= 0) {
		pl->xvel -= pl->dec;
		if (pl->xvel <= 0) pl->xvel = 0;
	} else if (pl->xvel < 0 && pl->acc >= 0) {
		pl->xvel += pl->dec;
		if (pl->xvel >= 0) pl->xvel = 0;
	} else {
		pl->xvel += pl->acc;

		//Limit velocity
		if (pl->xvel < -PXS_90) pl->xvel = -PXS_90;
		if (pl->xvel > PXS_210) pl->xvel = PXS_210;
	}

	//Gravity
	pl->yvel += pl->grav;
	if (pl->yvel > PXS_300) pl->yvel = PXS_300; //Limit velocity

	//Update position
	pl->x += pl->xvel;
	pl->y += pl->yvel;

	//Update position relative to the rope if grabbing one
	if (pl->state == PLAYER_STATE_GRABROPE) {
		if (FIXED_TO_INT(pl->y) >= 167) {
			pl->y = MAKE_FIXED(167);
			pl->yvel = 0;
		}

		pl->x = ctx.grabbed_rope.x - MAKE_FIXED(19);
	}
}

//Prevents the player character from moving across solids and pushable crates
static void handle_solids()
{
	Player* pl = &ctx.player;
	int limit;
	int i;

	//Start with the old position of the player character's bounding box
	int pl_left   = FIXED_TO_INT(pl->old_x) + PLAYER_BOX_OFFSET_X;
	int pl_right  = pl_left + PLAYER_BOX_WIDTH;
	int pl_top    = FIXED_TO_INT(pl->old_y);
	int pl_bottom = pl_top + pl->height;

	//Do the X axis
	if (pl->x > pl->old_x) { //Handle movement to the right
		limit = 30000;

		//Iterate through the solids to find the right limit
		for (i = 0; i < ctx.num_solids; i++) {
			Solid* sol = &ctx.solids[i];

			//Only solids of the SOL_FULL type are taken into account in the X
			//axis
			if (sol->type != SOL_FULL) continue;

			//Skip solids that are out of the reach of the player character's
			//bounding box in the opposite axis (Y)
			if (sol->top >= pl_bottom || sol->bottom <= pl_top) continue;

			if (sol->left < limit && sol->left >= pl_right) {
				limit = sol->left;
			}
		}

		//Iterate through the pushable crates to find the right limit
		for (i = 0; i < MAX_PUSHABLE_CRATES; i++) {
			int crate_left   = FIXED_TO_INT(ctx.pushable_crates[i].x);
			int crate_top    = PUSHABLE_CRATE_Y;
			int crate_bottom = crate_top + LEVEL_BLOCK_SIZE;

			//No more crates
			if (crate_left <= 0) break;

			//Skip crates that are out of the reach of the player character's
			//bounding box in the opposite axis (Y)
			if (crate_top >= pl_bottom || crate_bottom <= pl_top) continue;

			if (crate_left < limit && crate_left >= pl_right) {
				limit = crate_left;
			}
		}

		//Move to the new X position of the player character's bounding box
		pl_left = FIXED_TO_INT(pl->x) + PLAYER_BOX_OFFSET_X;
		pl_right = pl_left + PLAYER_BOX_WIDTH;

		//Apply the right limit
		if (pl_right >= limit) {
			pl_right = limit;
			pl_left = pl_right - PLAYER_BOX_WIDTH;
			pl->x = MAKE_FIXED(pl_left - PLAYER_BOX_OFFSET_X);
			pl->xvel = 0;
		}
	} else if (pl->x < pl->old_x) { //Handle movement to the left
		limit = 0;

		//Iterate through the solids to find the left limit
		for (i = 0; i < ctx.num_solids; i++) {
			Solid* sol = &ctx.solids[i];

			//Only solids of the SOL_FULL type are taken into account in the X
			//axis
			if (sol->type != SOL_FULL) continue;

			//Skip solids that are out of the reach of the player character's
			//bounding box in the opposite axis (Y)
			if (sol->top >= pl_bottom || sol->bottom <= pl_top) continue;

			if (sol->right > limit && sol->right <= pl_left) {
				limit = sol->right;
			}
		}

		//Iterate through the pushable crates to find the left limit
		for (i = 0; i < MAX_PUSHABLE_CRATES; i++) {
			int crate_left = FIXED_TO_INT(ctx.pushable_crates[i].x);
			int crate_right = crate_left + LEVEL_BLOCK_SIZE;
			int crate_top = PUSHABLE_CRATE_Y;
			int crate_bottom = crate_top + LEVEL_BLOCK_SIZE;

			//No more crates
			if (crate_left <= 0) break;

			//Skip crates that are out of the reach of the player character's
			//bounding box in the opposite axis (Y)
			if (crate_top >= pl_bottom || crate_bottom <= pl_top) continue;

			if (crate_right > limit && crate_right <= pl_left) {
				limit = crate_right;
			}
		}

		//Move to the new X position of the player character's bounding box
		pl_left = FIXED_TO_INT(pl->x) + PLAYER_BOX_OFFSET_X;
		pl_right = pl_left + PLAYER_BOX_WIDTH;

		//Apply the left limit
		if (pl_left <= limit) {
			pl_left = limit;
			pl_right = pl_left + PLAYER_BOX_WIDTH;
			pl->x = MAKE_FIXED(pl_left - PLAYER_BOX_OFFSET_X);
			pl->xvel = 0;
		}
	}

	//Do the Y axis
	if (pl->y > pl->old_y) { //Handle downward movement
		int ledge_right = 0;

		limit = 30000;

		//Iterate through the solids to find the bottom limit; additionally,
		//check if the player character's bounding box is on a ledge so we can
		//prevent a weird visual effect in which it looks like the player
		//character is standing on air
		for (i = 0; i < ctx.num_solids; i++) {
			Solid* sol = &ctx.solids[i];
			int type   = sol->type;
			int top    = sol->top;

			//Skip solids that are out of the reach of the player character's
			//bounding box in the opposite axis (X)
			if (sol->left >= pl_right || sol->right <= pl_left) continue;

			//Skip solids that are above the player character
			if (sol->bottom < pl_top) continue;

			if (type == SOL_FULL) {
				//Do the ledge detection
				if (ledge_right == 0 && pl->xvel == 0) {
					if (top == pl_bottom && sol->right <= pl_left + 4) {
						ledge_right = sol->right;
					}
				}
			} else if (type == SOL_PASSAGEWAY_EXIT) {
				//Prevent an undesirable ledge detection when the right side of
				//the player character's bounding box is on a passageway exit
				if (ledge_right != 0 && pl->xvel == 0) {
					if (sol->left <= pl_right) {
						ledge_right = 0;
					}
				}
			} else if (type == SOL_PASSAGEWAY_ENTRY) {
				//When moving down, ignore passageway entry solids, which
				//are intended to prevent the player character from leaving
				//the passageway through the entry
				continue;
			}

			//Determine the top of slope position the player character is at, if
			//any
			if (type == SOL_SLOPE_UP && pl_right < sol->right) {
				top = sol->bottom + (sol->left - pl_right);
			} else if (type == SOL_SLOPE_DOWN && pl_left > sol->left) {
				top = sol->top - (sol->left - pl_left);
			}

			if (top < limit) {
				if (top >= pl_bottom) {
					limit = top;
				} else if (type == SOL_SLOPE_UP) {
					limit = top;
				} else if (type == SOL_SLOPE_DOWN) {
					limit = top;
				} else if (type == SOL_KEEP_ON_TOP) {
					limit = top;
				}
			}
		}

		//Iterate through the pushable crates to find the bottom limit, as well
		//as the ledge the player character is on, if any
		for (i = 0; i < MAX_PUSHABLE_CRATES; i++) {
			int crate_left  = FIXED_TO_INT(ctx.pushable_crates[i].x);
			int crate_right = crate_left + LEVEL_BLOCK_SIZE;
			int crate_top   = PUSHABLE_CRATE_Y;

			//No more crates
			if (crate_left <= 0) break;

			//Skip crates that are out of the reach of the player character's
			//bounding box in the opposite axis (X)
			if (crate_left >= pl_right || crate_right <= pl_left) continue;

			//Do the ledge detection
			if (ledge_right == 0 && pl->xvel == 0) {
				if (crate_top == pl_bottom && crate_right <= pl_left + 4) {
					ledge_right = crate_right;
				}
			}

			if (crate_top < limit && crate_top >= pl_bottom) {
				limit = crate_top;
			}
		}

		//Move to the new Y position of the player character's bounding box
		pl_top = FIXED_TO_INT(pl->y);
		pl_bottom = pl_top + pl->height;

		if (pl_bottom >= limit) {
			//Move the player character to the right if on a ledge
			if (ledge_right != 0) {
				pl->x = MAKE_FIXED(ledge_right - PLAYER_BOX_OFFSET_X);
			}

			//Apply the bottom limit
			pl_bottom = limit;
			pl_top = pl_bottom - pl->height;
			pl->y = MAKE_FIXED(pl_top);
			pl->yvel = 0;
			pl->on_floor = true;
		}
	} else if (pl->y < pl->old_y) { //Handle upward movement
		limit = 0;

		//Iterate through the solids to find the top limit
		for (i = 0; i < ctx.num_solids; i++) {
			Solid* sol = &ctx.solids[i];

			//Skip solids that are out of the reach of the player character's
			//bounding box in the opposite axis (X)
			if (sol->left >= pl_right || sol->right <= pl_left) continue;

			//Skip passageway exit solids if the player character is moving
			//upwards at a high enough velocity, as when hitting a spring
			if (sol->type == SOL_PASSAGEWAY_EXIT && pl->yvel < -PXS_162) {
				continue;
			}

			if (sol->bottom > limit && sol->bottom <= pl_top) {
				limit = sol->bottom;
			}
		}

		//Move to the new Y position of the player character's bounding box
		pl_top = FIXED_TO_INT(pl->y);
		pl_bottom = pl_top + pl->height;

		//Apply the top limit
		if (pl_top <= limit) {
			pl_top = limit;
			pl_bottom = pl_top + pl->height;
			pl->y = MAKE_FIXED(pl_top);
			pl->yvel = 0;
		}
	}
}

//Acts if the player character is entering or leaving an underground
//passageway, which includes the vertical camera movement and opening the
//exit of the passageway
static void handle_passageways()
{
	Player* pl = &ctx.player;
	int pl_left = FIXED_TO_INT(pl->x) + PLAYER_BOX_OFFSET_X;
	int pl_top = FIXED_TO_INT(pl->y);
	int pl_bottom = pl_top + pl->height;
	int i;

	for (i = 0; i < MAX_PASSAGEWAYS; i++) {
		Passageway* pw = &ctx.passageways[i];
		int pw_left = pw->x;
		int pw_entry_right = pw_left + LEVEL_BLOCK_SIZE;

		if (pw_left <= 0) {
			break; //No more passageways
		}

		//Check if the player character is entering a passageway
		if (ctx.cur_passageway < 0 && pl_bottom >= FLOOR_Y + 4) {
			if (pl_left > pw_left && pl_left < pw_entry_right) {
				ctx.cur_passageway = i;

				//Move camera down
				if (!ctx.time_up) {
					ctx.camera.yvel = CAMERA_YVEL;
				}
			}
		}
	}

	//Check if the player character is leaving a passageway
	if (ctx.cur_passageway >= 0) {
		Passageway* pw = &ctx.passageways[ctx.cur_passageway];
		int pw_right = pw->x + pw->width;

		if (pl_left > pw_right - 32) {
			//Check if the player character is opening the passageway exit, but
			//only if moving upwards at a high enough velocity, as is the case 
			//when hitting a spring
			if (pl->yvel < -PXS_162 && pl_top < FLOOR_Y + 8) {
				int  pw_bit = (1 << ctx.cur_passageway);
				bool exit_opened = false;

				if (ctx.passageway_opened_exits & pw_bit) {
					exit_opened = true;
				}

				if (!exit_opened) {
					ctx.passageway_opened_exits |= pw_bit;

					add_crack_particles(pw_right - 16, 276);
					audio_play_sfx(SFX_HOLE);
				}
			}

			if (pl_top < FLOOR_Y - 54) {
				ctx.cur_passageway = -1;

				//Move camera up
				if (!ctx.time_up) {
					ctx.camera.yvel = -CAMERA_YVEL;
				}
			}
		}
	}
}

//Handles the interactions between the player character and other objects
static void handle_player_interactions()
{
	Player* pl    = &ctx.player;
	int pl_left   = FIXED_TO_INT(pl->x) + PLAYER_BOX_OFFSET_X;
	int pl_top    = FIXED_TO_INT(pl->y);
	int pl_right  = pl_left + PLAYER_BOX_WIDTH;
	int pl_bottom = pl_top + pl->height;
	bool collected_coin = false;
	int i;

	//Nothing to do if the player character is inactive
	if (pl->state == PLAYER_STATE_INACTIVE) return;

	//Handle coins
	for (i = 0; i < ctx.num_coins; i++) {
		Coin* coin = &ctx.coins[i];
		CoinSpark* spk;
		int coin_left   = coin->x   + 2;
		int coin_top    = coin->y   + 2;
		int coin_right  = coin_left + 4;
		int coin_bottom = coin_top  + 4;

		//Skip collected coins
		if (coin->x <= 0) continue;

		//Check if the bounding boxes overlap and skip if not
		if (pl_left   > coin_right)  continue;
		if (pl_right  < coin_left)   break;    //No more coins to check
		if (pl_bottom < coin_top)    continue;
		if (pl_top    > coin_bottom) continue;

		//The coin has been collected
		collected_coin = true;

		//Add coin spark
		spk = &ctx.coin_sparks[ctx.next_coin_spark];
		spk->x = coin->x;
		spk->y = coin->y;
		spk->gold = coin->gold;

		start_animation(ANIM_COIN_SPARKS + ctx.next_coin_spark);

		ctx.next_coin_spark++;
		ctx.next_coin_spark %= MAX_COIN_SPARKS;

		//Remove the coin
		coin->x = 0;

		//Add score
		ctx.score += coin->gold ? 100 : 50;
	}

	//Play a sound effect if the player character has collected a coin
	if (collected_coin) {
		audio_play_sfx(SFX_COIN);
	}

	//The player character does not interact with objects other than coins
	//if not in the normal state
	if (pl->state != PLAYER_STATE_NORMAL) return;

	//Handle pushable crates
	if (!input_right) {
		ctx.crate_push_remaining = SECS_07;
	}
	for (i = 0; i < MAX_PUSHABLE_CRATES; i++) {
		PushableCrate* crate = &ctx.pushable_crates[i];
		int px = FIXED_TO_INT(ctx.player.x) + 24;
		int py = FIXED_TO_INT(ctx.player.y) + 48;
		int crate_x = FIXED_TO_INT(crate->x);
		int crate_y = PUSHABLE_CRATE_Y;

		//If the X position of the crate is zero or negative, there are no more
		//crates to check
		if (crate->x <= 0) break;

		//Skip pushed crates
		if (crate->pushed) continue;

		//If the point at offset (24, 48) from the player character does not
		//overlap the crate, the player is not pushing it
		if (px < crate_x) break; //No more crates to check
		if (px > crate_x + LEVEL_BLOCK_SIZE) continue;
		if (py < crate_y) continue;
		if (py > crate_y + LEVEL_BLOCK_SIZE) continue;

		//If we got here, the player is pushing the crate
		ctx.crate_push_remaining--;
		if (ctx.crate_push_remaining <= 0) {
			//Finished pushing the crate
			ctx.crate_push_remaining = SECS_07;
			crate->show_arrow = false;
			crate->pushed = true;

			audio_play_sfx(SFX_CRATE);

			//No more interactions to check
			return;
		}
	}

	//Handle banana peels
	for (i = 0; i < ctx.num_banana_peels; i++) {
		MovingPeel* moving_peel = &ctx.moving_peels[MOVING_PEEL_SLIPPED];
		int peel_left   = ctx.banana_peels[i].x + 1;
		int peel_top    = ctx.banana_peels[i].y + 2;
		int peel_right  = peel_left + 6;
		int peel_bottom = peel_top;

		//Skip inexistent or removed peels
		if (ctx.banana_peels[i].x <= 0) continue;

		//Check if the bounding boxes overlap and skip if not
		if (pl_right  < peel_left)   continue;
		if (pl_left   > peel_right)  continue;
		if (pl_bottom < peel_top)    continue;
		if (pl_top    > peel_bottom) continue;

		pl->state = PLAYER_STATE_SLIP;

		//Make peel move
		moving_peel->x = MAKE_FIXED(ctx.banana_peels[i].x);
		moving_peel->y = MAKE_FIXED(ctx.banana_peels[i].y);
		moving_peel->xvel = PXS_150;
		moving_peel->yvel = -PXS_204;
		moving_peel->grav = PXSS_504;

		//For the destination Y position, use a value below the limit,
		//which is 400
		moving_peel->xdest = 0;
		moving_peel->ydest = 500;

		//Remove the peel
		ctx.banana_peels[i].x = 0;

		audio_play_sfx(SFX_SLIP);

		//No more interactions to check
		return;
	}

	//Handle gushes and gush cracks
	for (i = 0; i < ctx.num_gushes; i++) {
		int gush_left   = ctx.gushes[i].x + 3;
		int gush_top    = FIXED_TO_INT(ctx.gushes[i].y);
		int gush_right  = gush_left + 9;
		int gush_bottom = gush_top  + 24;

		//Check if the bounding boxes overlap and skip if not
		if (pl_right  < gush_left)   break;    //No more gushes to check
		if (pl_left   > gush_right)  continue;
		if (pl_bottom < gush_top)    continue;
		if (pl_top    > gush_bottom) continue;

		pl->state = PLAYER_STATE_THROWBACK;

		if (ctx.gushes[i].is_crack) {
			ctx.gushes[i].y = MAKE_FIXED(GUSH_INITIAL_Y + 34);
			ctx.gushes[i].yvel = -PXS_144;
			ctx.gushes[i].ydest = data_gush_move_pattern_2[1];
			ctx.gushes[i].is_crack = false;

			add_crack_particles(ctx.gushes[i].x + 6, 276);
		}

		audio_play_sfx(SFX_HIT);

		//No more interactions to check
		return;
	}

	//Handle springs
	for (i = 0; i < ctx.num_springs; i++) {
		int spring_left   = ctx.springs[i].x;
		int spring_top    = ctx.springs[i].y + 8;
		int spring_right  = spring_left + 16;
		int spring_bottom = spring_top;

		//Check if the bounding boxes overlap and skip if not
		if (pl_right  < spring_left)   break;    //No more springs to check
		if (pl_left   > spring_right)  continue;
		if (pl_bottom < spring_top)    continue;
		if (pl_top    > spring_bottom) continue;

		if (pl->yvel >= 0) {
			pl->yvel = -PXS_246;
			ctx.hit_spring = i;

			start_animation(ANIM_HIT_SPRING);
			audio_play_sfx(SFX_SPRING);

			//No more interactions to check
			return;
		}
	}

	//Handle ropes
	for (i = 0; i < ctx.num_ropes; i++) {
		int px          = FIXED_TO_INT(pl->x) + 21;
		int py          = FIXED_TO_INT(pl->y) + 28;
		int rope_left   = ctx.ropes[i].x;
		int rope_top    = ROPE_Y     + 5;
		int rope_right  = rope_left  + 4;
		int rope_bottom = rope_top   + 64;
		int rope_x      = ctx.ropes[i].x;

		//Check if the point at offset (21, 28) from the player character
		//overlaps the rope's bounding box and skip if not
		if (px < rope_left)   break;    //No more ropes to check
		if (px > rope_right)  continue;
		if (py < rope_top)    continue;
		if (py > rope_bottom) continue;

		pl->state = PLAYER_STATE_GRABROPE;

		//Make rope move
		ctx.grabbed_rope.x     = MAKE_FIXED(rope_x);
		ctx.grabbed_rope.xmin  = rope_x;
		ctx.grabbed_rope.xmax  = rope_x + 352;
		ctx.grabbed_rope.xvel  = PXS_258;
		ctx.grabbed_rope.index = i;

		//No more interactions to check
		return;
	}
}

//Acts when the player character reaches the X position of a trigger, which
//causes the appearance of a passing car or hen
static void handle_triggers()
{
	Trigger* tr = &ctx.triggers[ctx.next_trigger];

	//No more triggers to check if we have reached the end of the list or the
	//player character has not yet reached the next one
	if (tr->x == 0 || FIXED_TO_INT(ctx.player.x) < tr->x) return;

	if (tr->what == TRIGGER_HEN) {
		ctx.hen.x = MAKE_FIXED(tr->x - (VSCREEN_MAX_WIDTH / 2) - 32);
		ctx.hen.xvel = PXS_360;
		ctx.hen.acc = 0;
		start_animation(ANIM_HEN);
	} else { //If not a hen, then trigger a passing car
		ctx.passing_car.x = MAKE_FIXED(tr->x - (VSCREEN_MAX_WIDTH / 2) - 128);
		ctx.passing_car.xvel = PXS_1200;
		ctx.passing_car.color = tr->what;
		ctx.passing_car.threw_peel = false;
		ctx.passing_car.peel_throw_x = tr->x + 72;
		start_animation(ANIM_CAR_WHEELS);
	}

	ctx.next_trigger++;
}

//Does the specifics of the player character's current state
static void do_player_state_specifics()
{
	Player* pl = &ctx.player;
	bool state_changed = (pl->state != pl->old_state);

	if (pl->state == PLAYER_STATE_NORMAL) {
		pl->acc = 0;
		if (input_right) {
			pl->acc = PXSS_216;
		} else if (input_left) {
			pl->acc = -PXSS_216;
		}

		//Jump
		if (pl->on_floor && jump_timeout > 0) {
			pl->yvel = -PXS_156;
			jump_timeout = 0;
		}

		//Decide animation type
		if (!pl->on_floor) {
			pl->anim_type = PLAYER_ANIM_JUMP;
		} else if (pl->xvel > 0) {
			pl->anim_type = PLAYER_ANIM_WALK;
		} else if (pl->xvel < 0) {
			pl->anim_type = PLAYER_ANIM_WALKBACK;
		} else {
			pl->anim_type = PLAYER_ANIM_STAND;
		}
	} else if (pl->state == PLAYER_STATE_SLIP) {
		if (!state_changed && pl->on_floor) {
			pl->xvel = 0;

			//Get up on player input
			if (input_left && !old_input_left) {
				pl->state = PLAYER_STATE_GETUP;
			}
			if (input_right && !old_input_right) {
				pl->state = PLAYER_STATE_GETUP;
			}
			if (input_jump && !old_input_jump) {
				pl->state = PLAYER_STATE_GETUP;
			}
		}
	} else if (pl->state == PLAYER_STATE_GETUP) {
		//Prevent jump if the button is held until the character finishes
		//getting up
		jump_timeout = 0;

		if (pl->yvel >= 0) {
			pl->height = PLAYER_HEIGHT_NORMAL;
			if (pl->on_floor) {
				pl->state = PLAYER_STATE_NORMAL;
			}
		}
	} else if (pl->state == PLAYER_STATE_THROWBACK) {
		if (!state_changed && pl->on_floor) {
			pl->state = PLAYER_STATE_NORMAL;
		}
	} else if (pl->state == PLAYER_STATE_GRABROPE) {
		GrabbedRope rope = ctx.grabbed_rope;

		if (FIXED_TO_INT(pl->x) < rope.xmax - 16 && rope.xvel <= 0) {
			//Release the rope
			pl->state = PLAYER_STATE_NORMAL;
		}
	} else if (pl->state == PLAYER_STATE_FLICKER) {
		//Prevent jump if the button is held until the flicker finishes
		jump_timeout = 0;

		pl->flicker_delay--;
		if (pl->flicker_delay <= 0) {
			pl->state = PLAYER_STATE_NORMAL;
		}
	}
}

//Checks if the player character has fallen into a deep hole on the ground
//and plays the fall sound effect if so
static void handle_fall_sound()
{
	Player* pl = &ctx.player;
	int pl_bottom = FIXED_TO_INT(pl->y) + pl->height;
	bool in_passageway = (ctx.cur_passageway >= 0);

	if (!ctx.time_up && !pl->fell && !in_passageway) {
		if (pl_bottom > FLOOR_Y + 8 && pl->yvel > 0) {
			audio_play_sfx(SFX_FALL);
			pl->fell = true;
		}
	}
}

//Handles the respawning (reappearance) of the player character after
//falling into a deep hole
static void handle_respawn()
{
	int rx = 0, ry = 0;
	int i;

	//No respawn on time up or if the player character's Y position is
	//above (lower than) 324
	if (ctx.time_up || FIXED_TO_INT(ctx.player.y) < 324) return;

	for (i = 0; i < ctx.num_respawn_points; i++) {
		RespawnPoint* rp = &ctx.respawn_points[i];

		//Leave the loop on the first respawn point that does not exist or
		//is to the right of the player character
		if (rp->x <= 0 || rp->x > FIXED_TO_INT(ctx.player.x)) break;

		rx = rp->x;
		ry = rp->y;
	}

	ctx.player.x = MAKE_FIXED(rx);
	ctx.player.y = MAKE_FIXED(ry);
	ctx.player.old_x = MAKE_FIXED(rx);
	ctx.player.old_y = MAKE_FIXED(ry);
	ctx.player.state = PLAYER_STATE_FLICKER;
	ctx.player.fell = false;

	//Retreat camera if needed
	if (FIXED_TO_INT(ctx.camera.x) > rx - 64) {
		ctx.camera.xdest = rx - 64;
		ctx.camera.xvel = -CAMERA_XVEL;
	}

	audio_stop_sfx(SFX_FALL);
	audio_play_sfx(SFX_RESPAWN);
}

//Acts if the player character's state has changed
static void handle_player_state_change()
{
	Player* pl = &ctx.player;

	//Nothing to do if the state has not changed
	if (pl->state == pl->old_state) return;

	pl->acc = 0;
	pl->dec = 0;
	pl->height = PLAYER_HEIGHT_NORMAL;

	switch (pl->state) {
		case PLAYER_STATE_NORMAL:
			pl->dec = PXSS_252;
			pl->grav = PXSS_234;
			break;

		case PLAYER_STATE_SLIP:
			pl->xvel = -PXS_12;
			pl->yvel = -PXS_24;
			pl->height = PLAYER_HEIGHT_SLIP;
			pl->anim_type = PLAYER_ANIM_SLIP;
			break;

		case PLAYER_STATE_GETUP:
			pl->xvel = 0;
			pl->yvel = -PXS_120;
			pl->height = PLAYER_HEIGHT_SLIP;
			pl->anim_type = PLAYER_ANIM_SLIPREV;
			break;

		case PLAYER_STATE_THROWBACK:
			pl->xvel = -PXS_102;
			pl->yvel = -PXS_144;
			pl->anim_type = PLAYER_ANIM_THROWBACK;
			break;

		case PLAYER_STATE_GRABROPE:
			pl->grav = 0;
			pl->xvel = 0;
			pl->yvel = PXS_120;
			pl->anim_type = PLAYER_ANIM_GRABROPE;
			break;

		case PLAYER_STATE_FLICKER:
			pl->flicker_delay = SECS_05;
			pl->grav = 0;
			pl->xvel = 0;
			pl->yvel = 0;
			pl->anim_type = PLAYER_ANIM_STAND;
			break;

		case PLAYER_STATE_INACTIVE:
			pl->xvel = 0;
			pl->yvel = 0;
			pl->acc = 0;
			pl->grav = 0;
			break;
	}
}

//Updates the position of the camera
static void move_camera()
{
	PlayCamera* cam = &ctx.camera;

	//Horizontal camera movement
	if (cam->xvel != 0) {
		cam->x += cam->xvel;

		if (cam->xvel > 0 && FIXED_TO_INT(cam->x) >= cam->xdest) {
			cam->x = MAKE_FIXED(cam->xdest);
			cam->xvel = 0;
		} else if (cam->xvel < 0 && FIXED_TO_INT(cam->x) <= cam->xdest) {
			cam->x = MAKE_FIXED(cam->xdest);
			cam->xvel = 0;
		}
	}

	//Vertical camera movement
	if (cam->yvel != 0) {
		cam->y += cam->yvel;

		if (cam->yvel < 0 && cam->y <= 0) {
			cam->y = 0;
			cam->yvel = 0;
		} else if (cam->yvel > 0 && FIXED_TO_INT(cam->y) >= 95) {
			cam->y = MAKE_FIXED(95);
			cam->yvel = 0;
		}
	}

	position_camera();
}

//Prevents the player character from moving off the level's boundaries
static void keep_player_within_limits()
{
	if (FIXED_TO_INT(ctx.player.x) < 48) {
		ctx.player.x = MAKE_FIXED(48);
		ctx.player.xvel = 0;

		if (ctx.player.on_floor) {
			ctx.player.anim_type = PLAYER_ANIM_STAND;
		}
	}
}

//Acts if the player character's animation type has changed
static void handle_player_animation_change()
{
	int  anim_type = ctx.player.anim_type;

	bool loop = false;
	bool reverse = false;
	int  num_frames = 0;
	int  delay = 0;

	//Nothing to do if the animation has not changed
	if (anim_type == ctx.player.old_anim_type) return;

	switch (anim_type) {
		case PLAYER_ANIM_STAND:
			loop = false;
			reverse = false;
			num_frames = 1;
			delay = 0;
			break;

		case PLAYER_ANIM_WALK:
			loop = true;
			reverse = false;
			num_frames = 6;
			delay = SECS_01;
			break;

		case PLAYER_ANIM_WALKBACK:
			loop = true;
			reverse = true;
			num_frames = 6;
			delay = SECS_01;
			break;

		case PLAYER_ANIM_JUMP:
			loop = false;
			reverse = false;
			num_frames = 1;
			delay = 0;
			break;

		case PLAYER_ANIM_SLIP:
			loop = false;
			reverse = false;
			num_frames = 4;
			delay = SECS_005;
			break;

		case PLAYER_ANIM_SLIPREV:
			loop = false;
			reverse = true;
			num_frames = 4;
			delay = SECS_005;
			break;

		case PLAYER_ANIM_THROWBACK:
			loop = false;
			reverse = false;
			num_frames = 3;
			delay = SECS_005;
			break;

		case PLAYER_ANIM_GRABROPE:
			loop = false;
			reverse = false;
			num_frames = 1;
			delay = 0;
			break;
	}

	set_animation(ANIM_PLAYER, true, loop, reverse, num_frames, delay);
}

//Updates all animations
static void update_animations()
{
	int i;

	//Set animation speed for bus wheels
	ctx.anims[ANIM_BUS_WHEELS].running = false;
	if (ctx.bus.xvel > 0) {
		int max_delay = SECS_01;
		if (ctx.bus.xvel > PXS_84)  max_delay = SECS_005;
		if (ctx.bus.xvel > PXS_132) max_delay = SECS_002;

		ctx.anims[ANIM_BUS_WHEELS].running = true;
		ctx.anims[ANIM_BUS_WHEELS].max_delay = max_delay;

		if (ctx.anims[ANIM_BUS_WHEELS].delay > max_delay) {
			ctx.anims[ANIM_BUS_WHEELS].delay = max_delay;
		}
	}

	//Update animations
	for (i = 0; i < NUM_ANIMS; i++) {
		Anim* anim = &ctx.anims[i];

		if (!anim->running) continue;

		anim->delay--;
		if (anim->delay > 0) continue;

		anim->delay = anim->max_delay;

		if (anim->reverse) {
			anim->frame--;

			if (anim->frame < 0) {
				anim->frame = anim->loop ? anim->num_frames - 1 : 0;
			}
		} else {
			anim->frame++;

			if (anim->frame >= anim->num_frames) {
				anim->frame = anim->loop ? 0 : anim->num_frames - 1;
			}
		}
	}
}

//Moves the arrows indicating that a crate is pushable
static void move_push_arrow()
{
	int xoffs;

	ctx.push_arrow.xoffs += ctx.push_arrow.xvel;
	xoffs = FIXED_TO_INT(ctx.push_arrow.xoffs);

	if (xoffs >= 8) {
		xoffs = 8;

		ctx.push_arrow.xoffs = MAKE_FIXED(xoffs);
		ctx.push_arrow.xvel = -PXS_30;
	} else if (xoffs < 0) {
		xoffs = 0;

		ctx.push_arrow.xoffs = MAKE_FIXED(xoffs);
		ctx.push_arrow.xvel = 0;
	}

	ctx.push_arrow.delay--;
	if (ctx.push_arrow.delay > 0) return;

	ctx.push_arrow.delay = 0;

	if (xoffs == 0) {
		ctx.push_arrow.xvel = PXS_30;
		ctx.push_arrow.delay = SECS_1;
	}
}

//Positions the first light pole (the position of the second pole is calculated
//later when rendering)
static void position_light_pole()
{
	int camx = FIXED_TO_INT(ctx.camera.x) + (VSCREEN_MAX_WIDTH / 2);
	ctx.pole_x = camx - (camx % POLE_DISTANCE) + 16;
}

//Updates the sequences, like the player character entering the bus when the
//level's goal is reached
//
//Normal play (SEQ_NORMAL_PLAY) is treated as one of the sequences and is where
//the start of a "goal reached" or "time up" sequence is checked
static void update_sequence()
{
	Player* pl = &ctx.player;
	Bus* bus = &ctx.bus;
	PlayCamera* cam = &ctx.camera;
	MovingPeel* thrown_peel = &ctx.moving_peels[MOVING_PEEL_THROWN];

	//Cutscene objects
	CutsceneObject* cutscene_player = &ctx.cutscene_objects[0];
	CutsceneObject* bearded_man = &ctx.cutscene_objects[1];
	CutsceneObject* bird = &ctx.cutscene_objects[1];
	CutsceneObject* dung = &ctx.cutscene_objects[0];
	CutsceneObject* flagman = &ctx.cutscene_objects[1];

	//Cutscene object animations
	Anim* cutscene_player_anim = &ctx.anims[ANIM_CUTSCENE_OBJECTS + 0];
	Anim* bearded_man_anim = &ctx.anims[ANIM_CUTSCENE_OBJECTS + 1];
	Anim* bird_anim = &ctx.anims[ANIM_CUTSCENE_OBJECTS + 1];
	Anim* flagman_anim = &ctx.anims[ANIM_CUTSCENE_OBJECTS + 1];

	//Positions
	int pl_x = FIXED_TO_INT(pl->x);
	int pl_y = FIXED_TO_INT(pl->y);
	int bus_x = FIXED_TO_INT(bus->x);
	int cutscene_player_x = FIXED_TO_INT(cutscene_player->x);
	int bearded_man_x = FIXED_TO_INT(bearded_man->x);
	int bearded_man_y = FIXED_TO_INT(bearded_man->y);
	int bird_x = FIXED_TO_INT(bird->x);
	int dung_y = FIXED_TO_INT(dung->y);
	int hen_x = FIXED_TO_INT(ctx.hen.x);
	int flagman_x = FIXED_TO_INT(flagman->x);

	ctx.wipe_in = false;
	ctx.wipe_out = false;

	ctx.sequence_delay--;
	if (ctx.sequence_delay > 0) return;

	ctx.sequence_delay = 0;

	switch (ctx.sequence_step) {
		//----------------------------------------------------------------------
		case 0: //SEQ_NORMAL_PLAY_START
			move_bus_to_end();
			ignore_user_input = false;
			cam->follow_player = true;
			cam->fixed_at_leftmost = false;
			ctx.time_running = true;
			ctx.time_delay = SECS_1;
			ctx.can_pause = true;
			ctx.sequence_step = SEQ_NORMAL_PLAY;
			break;


		//----------------------------------------------------------------------
		case 1: //SEQ_NORMAL_PLAY
			if (pl_x >= ctx.level_size_pixels - 426) {
				ctx.goal_reached = true;
				ctx.time_up = false;
			}
			if (ctx.time_up || ctx.goal_reached) {
				ctx.can_pause = false;
				ctx.time_running = false;
				ignore_user_input = true;
				input_left = false;
				input_right = false;
				input_jump = false;
				jump_timeout = 0;

				if (ctx.time_up) {
					ctx.sequence_delay = SECS_1;
					if (pl_x >= ctx.level_size_pixels - 960) {
						ctx.sequence_step = SEQ_TIMEUP_BUS_NEAR;
					} else {
						ctx.sequence_step = SEQ_TIMEUP_BUS_FAR;
					}
				} else { //Goal reached
					input_right = true;
					ctx.sequence_step = SEQ_GOAL_REACHED;
				}
			}
			break;


		//----------------------------------------------------------------------
		case 10: //SEQ_INITIAL
			//Start with bus rear door open
			ctx.anims[ANIM_BUS_DOOR_REAR].frame = 3;
			ctx.anims[ANIM_BUS_DOOR_REAR].reverse = true;

			ignore_user_input = true;
			ctx.time_running = false;

			if (ctx.skip_initial_sequence) {
				move_bus_to_end();
				ctx.sequence_step = SEQ_NORMAL_PLAY_START;
			} else {
				ctx.sequence_step++;
			}
			ctx.sequence_delay = SECS_1;

			break;

		case 11:
			start_animation(ANIM_BUS_DOOR_REAR);
			bus->acc = PXSS_252;
			bus->xvel = PXS_6;
			ctx.sequence_delay = SECS_2;
			ctx.sequence_step = SEQ_NORMAL_PLAY_START;
			break;


		//----------------------------------------------------------------------
		case 20: //SEQ_BUS_LEAVING
			//Bus leaves while closing the front door
			ctx.anims[ANIM_BUS_DOOR_FRONT].reverse = true;
			start_animation(ANIM_BUS_DOOR_FRONT);
			bus->acc = PXSS_252;
			bus->xvel = PXS_6;
			ctx.sequence_delay = SECS_2;
			ctx.sequence_step++;
			break;

		case 21:
			//Screen wipes to black
			ctx.wipe_out = true;
			ctx.sequence_delay = SECS_1;
			ctx.sequence_step++;
			break;

		case 22:
			ctx.sequence_step = SEQ_FINISHED;
			break;


		//----------------------------------------------------------------------
		case 30: //SEQ_TIMEUP_BUS_NEAR
			//Camera moves towards the bus
			if (ctx.passing_car.x > 0) break; //Wait until the passing car and hen are
			if (ctx.hen.x > 0) break; //not visible anymore
			cam->follow_player = false;
			cam->xdest = ctx.level_size_pixels;
			cam->xvel = CAMERA_XVEL;
			cam->yvel = 0;
			ctx.sequence_step++;
			break;

		case 31:
			//Camera stops and bus leaves
			if (cam->xvel != 0) break;
			if (cam->yvel != 0) break;
			cam->fixed_at_rightmost = true;
			ctx.sequence_delay = SECS_02;
			ctx.sequence_step = SEQ_BUS_LEAVING;
			break;


		//----------------------------------------------------------------------
		case 40: //SEQ_TIMEUP_BUS_FAR
			//Screen wipes to black
			cam->follow_player = false;
			cam->xvel = 0;
			cam->yvel = 0;
			ctx.wipe_out = true;
			ctx.sequence_delay = SECS_05;
			ctx.sequence_step++;
			break;

		case 41:
			//Camera is placed so the bus is visible and screen wipes from
			//black
			pl->state = PLAYER_STATE_INACTIVE;
			cam->x = cam->xmax;
			cam->y = 0;
			cam->fixed_at_rightmost = true;
			ctx.passing_car.x = 0;
			ctx.hen.x = 0;
			ctx.wipe_in = true;
			ctx.sequence_delay = SECS_05;
			ctx.sequence_step++;
			break;

		case 42:
			ctx.sequence_step = SEQ_BUS_LEAVING;
			break;


		//----------------------------------------------------------------------
		case 50: //SEQ_GOAL_REACHED
			if (ctx.goal_scene == 3) {
				if (pl_x > bus_x + 192) {
					//A banana peel is thrown from the right side of the screen
					thrown_peel->x = MAKE_FIXED(ctx.level_size_pixels);
					thrown_peel->y = MAKE_FIXED(BUS_Y + 72);
					thrown_peel->xvel = -PXS_510;
					thrown_peel->yvel = PXS_204;
					thrown_peel->grav = PXSS_504;
					thrown_peel->xdest = bus_x + 345;
					thrown_peel->ydest = 256;
					ctx.sequence_step++;
				}
			} else if (ctx.goal_scene == 4) {
				if (pl_x >= bus_x + 120) {
					//A bird appears
					bird->type = COBJ_BIRD;
					bird->x = MAKE_FIXED(ctx.level_size_pixels - 584);
					bird->y = MAKE_FIXED(120);
					bird->xvel = PXS_300;
					bird_anim->running = true;
					bird_anim->frame = 0;
					bird_anim->num_frames = 4;
					bird_anim->delay = SECS_01;
					bird_anim->max_delay = SECS_01;
					bird_anim->loop = true;
					ctx.sequence_step++;
				}
			} else {
				ctx.sequence_step++;
			}
			break;

		case 51:
			if (pl_x >= bus_x + 256) {
				//Player character decelerates
				pl->x = MAKE_FIXED(bus_x + 256);
				input_right = false;
				ctx.sequence_step++;
			}
			break;

		case 52:
			ctx.sequence_step = SEQ_GOAL_REACHED_SCENE1;
			switch (ctx.goal_scene) {
				case 2: ctx.sequence_step = SEQ_GOAL_REACHED_SCENE2; break;
				case 3: ctx.sequence_step = SEQ_GOAL_REACHED_SCENE3; break;
				case 4: ctx.sequence_step = SEQ_GOAL_REACHED_SCENE4; break;
				case 5: ctx.sequence_step = SEQ_GOAL_REACHED_SCENE5; break;
			}
			break;


		//----------------------------------------------------------------------
		case 60: //SEQ_GOAL_REACHED_SCENE1
			if (pl->xvel <= 0 || pl_x >= bus_x + 342) {
				//Player character jumps into the bus
				pl->x = MAKE_FIXED(bus_x + 342);
				pl->xvel = 0;
				jump_timeout = JUMP_TIMEOUT; //Trigger a jump
				ctx.sequence_step++;
			}
			break;

		case 61:
			if (pl->yvel > 0 && pl_y >= BUS_Y + 36) {
				//Player character is now in the bus and score count starts
				show_player_in_bus();
				start_score_count();
				ctx.sequence_step++;
			}
			break;

		case 62:
			if (!ctx.counting_score) {
				//Score count finished
				ctx.sequence_delay = SECS_05;
				ctx.sequence_step++;
			}
			break;

		case 63:
			ctx.sequence_step = SEQ_BUS_LEAVING;
			break;


		//----------------------------------------------------------------------
		case 70: //SEQ_GOAL_REACHED_SCENE2
			if (pl->xvel <= 0 || pl_x >= bus_x + 342) {
				//Player character jumps into the bus
				pl->x = MAKE_FIXED(bus_x + 342);
				pl->xvel = 0;
				jump_timeout = JUMP_TIMEOUT; //Trigger a jump
				ctx.sequence_step++;
			}
			break;

		case 71:
			if (pl->yvel > 0 && pl_y >= BUS_Y + 36) {
				//Player character is now in the bus and score count starts
				show_player_in_bus();
				start_score_count();
				ctx.sequence_step++;
			}
			break;

		case 72:
			if (!ctx.counting_score) {
				//Score count finished
				ctx.sequence_delay = SECS_05;
				ctx.sequence_step++;
			}
			break;

		case 73:
			//Bus front door closes
			start_animation(ANIM_BUS_DOOR_FRONT);
			ctx.sequence_delay = SECS_05;
			ctx.sequence_step++;
			break;

		case 74:
			//Bearded man comes from the right side of the screen
			bus->front_character = BUS_FRONT_CHAR_NONE;
			bearded_man->type = COBJ_BEARDED_MAN_WALK;
			bearded_man->x = MAKE_FIXED(ctx.level_size_pixels);
			bearded_man->y = MAKE_FIXED(203);
			bearded_man->xvel = -PXS_150;
			bearded_man_anim->running = true;
			bearded_man_anim->frame = 0;
			bearded_man_anim->num_frames = 6;
			bearded_man_anim->delay = SECS_01;
			bearded_man_anim->max_delay = SECS_01;
			bearded_man_anim->loop = true;
			ctx.sequence_step++;
			break;

		case 75:
			if (bearded_man_x <= bus_x + 380) {
				//Bearded man decelerates
				bearded_man->x = MAKE_FIXED(bus_x + 380);
				bearded_man->acc = PXSS_252;
				ctx.sequence_step++;
			}
			break;

		case 76:
			if (bearded_man->xvel >= 0 || bearded_man_x <= bus_x + 337) {
				//Bearded man stops and bus front door opens
				bearded_man->type = COBJ_BEARDED_MAN_STAND;
				bearded_man->x = MAKE_FIXED(bus_x + 337);
				bearded_man->xvel = 0;
				bearded_man->acc = 0;
				bearded_man_anim->frame = 0;
				bearded_man_anim->num_frames = 1;
				ctx.anims[ANIM_BUS_DOOR_FRONT].reverse = false;
				start_animation(ANIM_BUS_DOOR_FRONT);
				ctx.sequence_delay = SECS_05;
				ctx.sequence_step++;
			}
			break;

		case 77:
			//Bearded man jumps into the bus
			bearded_man->type = COBJ_BEARDED_MAN_JUMP;
			bearded_man->yvel = -PXS_156;
			bearded_man->grav = PXSS_234;
			ctx.sequence_step++;
			break;

		case 78:
			if (bearded_man_y >= BUS_Y + 35 && bearded_man->yvel > 0) {
				bearded_man->type = COBJ_NONE;
				bus->front_character = BUS_FRONT_CHAR_BEARDED_MAN;
				ctx.sequence_delay = SECS_02;
				ctx.sequence_step++;
			}
			break;

		case 79:
			ctx.sequence_step = SEQ_BUS_LEAVING;
			break;


		//----------------------------------------------------------------------
		case 80: //SEQ_GOAL_REACHED_SCENE3
			//Player character slips on a banana peel and hits the floor
			if (pl->state == PLAYER_STATE_SLIP) {
				ctx.sequence_delay = SECS_07;
				ctx.sequence_step++;
			}
			break;

		case 81:
			input_right = !input_right;
			old_input_right = !input_right;
			if (pl->state == PLAYER_STATE_GETUP) {
				//Player character gets up after slipping on a banana peel
				//and starts walking again
				input_right = true;
				old_input_right = false;
				ctx.sequence_step++;
			}
			break;

		case 82:
			if (pl_x >= bus_x + 342) {
				//Player character jumps into the bus
				pl->x = MAKE_FIXED(bus_x + 342);
				pl->xvel = 0;
				input_right = false;
				jump_timeout = JUMP_TIMEOUT; //Trigger a jump
				ctx.sequence_step++;
			}
			break;

		case 83:
			if (pl->yvel > 0 && pl_y >= BUS_Y + 36) {
				//Player character is now in the bus and score count starts
				show_player_in_bus();
				start_score_count();
				ctx.sequence_step++;
			}
			break;

		case 84:
			if (!ctx.counting_score) {
				//Score count finished
				ctx.sequence_delay = SECS_05;
				ctx.sequence_step++;
			}
			break;

		case 85:
			ctx.sequence_step = SEQ_BUS_LEAVING;
			break;


		//----------------------------------------------------------------------
		case 90: //SEQ_GOAL_REACHED_SCENE4
			if (pl_x >= bus_x + 342) {
				//Player character stops at bus front door
				pl->x = MAKE_FIXED(bus_x + 342);
				pl->xvel = 0;
			}
			if (bird_x >= bus_x + 354) {
				//Bird dung appears
				dung->type = COBJ_DUNG;
				dung->x = MAKE_FIXED(bus_x + 354);
				dung->y = bird->y;
				dung->yvel = PXS_252;
				ctx.sequence_step++;
			}
			break;

		case 91:
			if (dung_y >= pl_y + 12) {
				//Bird dung hits the player character
				dung->type = COBJ_NONE;
				dung->yvel = 0;
				pl->state = PLAYER_STATE_INACTIVE;
				cutscene_player->type = COBJ_PLAYER_CLEAN_DUNG;
				cutscene_player->x = pl->x;
				cutscene_player->y = pl->y;
				ctx.sequence_delay = SECS_02;
				ctx.sequence_step++;
			}
			break;

		case 92:
			//Player character cleans the dung
			cutscene_player_anim->running = true;
			cutscene_player_anim->frame = 0;
			cutscene_player_anim->num_frames = 9;
			cutscene_player_anim->delay = SECS_02;
			cutscene_player_anim->max_delay = SECS_02;
			cutscene_player_anim->loop = false;
			ctx.sequence_delay = SECS_2;
			ctx.sequence_step++;
			break;

		case 93:
			//Player character finishes cleaning the dung
			pl->state = PLAYER_STATE_NORMAL;
			cutscene_player->type = COBJ_NONE;
			ctx.sequence_delay = SECS_02;
			ctx.sequence_step++;
			break;

		case 94:
			//Player character jumps into the bus
			jump_timeout = JUMP_TIMEOUT; //Trigger a jump
			ctx.sequence_step++;
			break;

		case 95:
			if (pl->yvel > 0 && pl_y >= BUS_Y + 36) {
				//Player character is now in the bus and score count starts
				show_player_in_bus();
				start_score_count();
				ctx.sequence_step++;
			}
			break;

		case 96:
			if (!ctx.counting_score) {
				//Score count finished
				ctx.sequence_delay = SECS_05;
				ctx.sequence_step++;
			}
			break;

		case 97:
			ctx.sequence_step = SEQ_BUS_LEAVING;
			break;


		//----------------------------------------------------------------------
		case 100: //SEQ_GOAL_REACHED_SCENE5
			if (pl->xvel <= 0 || pl_x >= bus_x + 342) {
				//Player character jumps into the bus
				pl->x = MAKE_FIXED(bus_x + 342);
				pl->xvel = 0;
				jump_timeout = JUMP_TIMEOUT; //Trigger a jump
				ctx.sequence_step++;
			}
			break;

		case 101:
			//Bus leaves before the player character can enter it
			start_animation(ANIM_BUS_DOOR_FRONT);
			bus->acc = PXSS_252;
			bus->xvel = PXS_6;
			ctx.sequence_step++;
			break;

		case 102:
			if (bus_x >= ctx.level_size_pixels + 32) {
				//Player character starts running crazily
				bus->acc = 0;
				bus->xvel = 0;
				pl->state = PLAYER_STATE_INACTIVE;
				cutscene_player->type = COBJ_PLAYER_RUN;
				cutscene_player->x = pl->x;
				cutscene_player->y = pl->y;
				cutscene_player->xvel = PXS_126;
				cutscene_player->acc = PXSS_504;
				cutscene_player_anim->running = true;
				cutscene_player_anim->num_frames = 4;
				cutscene_player_anim->loop = true;
				cutscene_player_anim->delay = SECS_01;
				cutscene_player_anim->max_delay = SECS_01;
				ctx.sequence_step++;
			}
			break;

		case 103:
			if (cutscene_player_x >= ctx.level_size_pixels + 32) {
				//Score count starts
				start_score_count();
				cutscene_player->xvel = 0;
				cutscene_player->acc = 0;
				ctx.sequence_step++;
			}
			break;

		case 104:
			if (!ctx.counting_score) {
				//Score count finished
				ctx.sequence_delay = SECS_05;
				ctx.sequence_step++;
			}
			break;

		case 105:
			//Screen wipes to black
			ctx.wipe_out = true;
			ctx.sequence_delay = SECS_1;
			ctx.sequence_step++;
			break;

		case 106:
			ctx.sequence_step = SEQ_FINISHED;
			break;


		//----------------------------------------------------------------------
		case 110: //SEQ_ENDING
			//Ending sequence, with a traffic jam and a flagman
			pl->state = PLAYER_STATE_INACTIVE;

			cam->x = MAKE_FIXED(672);

			bus->x = MAKE_FIXED(96);
			bus->xvel = 0;
			bus->route_sign = 0; //Finish (checkered flag) sign

			flagman->type = COBJ_FLAGMAN;
			flagman->x = MAKE_FIXED(992);
			flagman->y = MAKE_FIXED(180);
			flagman_anim->running = false;
			flagman_anim->loop = false;
			flagman_anim->reverse = false;
			flagman_anim->frame = 3;
			flagman_anim->num_frames = 4;
			flagman_anim->delay = SECS_01;
			flagman_anim->max_delay = SECS_01;

			set_animation(ANIM_CAR_WHEELS, false, true, false, 2, SECS_01);

			ctx.sequence_delay = SECS_1;
			ctx.sequence_step++;
			break;

		case 111:
			//Camera moves to the right
			cam->xvel = (CAMERA_XVEL / 4);
			cam->xdest = 992;
			ctx.sequence_delay = SECS_3;
			ctx.sequence_step++;
			break;

		case 112:
			//Traffic jam starts moving
			bus->xvel = PXS_72;
			ctx.anims[ANIM_CAR_WHEELS].delay = SECS_01;
			ctx.anims[ANIM_CAR_WHEELS].max_delay = SECS_01;
			start_animation(ANIM_CAR_WHEELS);
			ctx.sequence_step++;
			break;

		case 113:
			if (bus_x >= 232) {
				//Traffic jam stops
				bus->x = MAKE_FIXED(232);
				bus->xvel = 0;
				ctx.anims[ANIM_CAR_WHEELS].running = false;
				ctx.anims[ANIM_CAR_WHEELS].frame = 0;
				ctx.sequence_delay = SECS_1;
				ctx.sequence_step++;
			}
			break;

		case 114:
			//Player character appears from the left side of the screen and
			//is running crazily
			cutscene_player->type = COBJ_PLAYER_RUN;
			cutscene_player->x = MAKE_FIXED(744);
			cutscene_player->y = MAKE_FIXED(204);
			cutscene_player->xvel = PXS_210;
			cutscene_player_anim->running = true;
			cutscene_player_anim->num_frames = 4;
			cutscene_player_anim->loop = true;
			cutscene_player_anim->delay = SECS_01;
			cutscene_player_anim->max_delay = SECS_01;
			ctx.sequence_step++;
			break;

		case 115:
			if (cutscene_player_x > flagman_x && !ctx.player_reached_flagman) {
				//Player character reaches the flagman, who swings the flag
				ctx.player_reached_flagman = true;
				flagman_anim->frame = 0;
				flagman_anim->running = true;
			}
			if (cutscene_player_x >= 1128) {
				//Player character decelerates
				cutscene_player->x = MAKE_FIXED(1128);
				cutscene_player->acc = -PXSS_252;
				ctx.sequence_step++;
			}
			break;

		case 116:
			if (cutscene_player->xvel <= PXS_180) {
				if (cutscene_player->type == COBJ_PLAYER_RUN) {
					cutscene_player->type = COBJ_PLAYER_WALK;
					cutscene_player->x += MAKE_FIXED(8);
				}
			}
			if (cutscene_player->xvel <= 0 || cutscene_player_x >= 1216) {
				//Player character stops
				cutscene_player->type = COBJ_PLAYER_STAND;
				cutscene_player->x = MAKE_FIXED(1216);
				cutscene_player->xvel = 0;
				cutscene_player->acc = 0;
				cutscene_player_anim->running = false;
				cutscene_player_anim->frame = 0;
				ctx.sequence_delay = SECS_1;
				ctx.sequence_step++;
			}
			break;

		case 117:
			//Traffic jam starts moving
			bus->xvel = PXS_72;
			start_animation(ANIM_CAR_WHEELS);
			ctx.sequence_step++;
			break;

		case 118:
			if (bus_x >= 504) {
				//Traffic jam stops
				bus->x = MAKE_FIXED(504);
				bus->xvel = 0;
				ctx.anims[ANIM_CAR_WHEELS].running = false;
				ctx.anims[ANIM_CAR_WHEELS].frame = 0;
				ctx.sequence_delay = SECS_1;
				ctx.sequence_step++;
			}
			break;

		case 119:
			//Hen appears from the left side of the screen
			ctx.hen.x = MAKE_FIXED(760);
			ctx.hen.xvel = PXS_360;
			start_animation(ANIM_HEN);
			ctx.sequence_step++;
			break;

		case 120:
			if (hen_x >= 944) {
				//Hen decelerates
				ctx.hen.x = MAKE_FIXED(944);
				ctx.hen.acc = -PXSS_252;
				ctx.sequence_step++;
			}
			break;

		case 121:
			if (hen_x > flagman_x && !ctx.hen_reached_flagman) {
				//Hen reaches the flagman, who swings the flag
				ctx.hen_reached_flagman = true;
				flagman_anim->frame = 0;
				flagman_anim->running = true;
			}
			if (ctx.hen.xvel <= 0 || hen_x >= 1176) {
				//Hen stops
				ctx.hen.x = MAKE_FIXED(1176);
				ctx.hen.xvel = 0;
				ctx.hen.acc = 0;
				ctx.anims[ANIM_HEN].running = false;
				ctx.anims[ANIM_HEN].frame = 1;
				ctx.sequence_delay = SECS_1;
				ctx.sequence_step++;
			}
			break;

		case 122:
			//Traffic jam starts moving
			bus->xvel = PXS_72;
			start_animation(ANIM_CAR_WHEELS);
			ctx.sequence_step++;
			break;

		case 123:
			if (bus_x >= 764) {
				//Bus reaches the flagman, who swings the flag
				ctx.bus_reached_flagman = true;
				flagman_anim->frame = 0;
				flagman_anim->running = true;

				//Traffic jam stops
				bus->x = MAKE_FIXED(764);
				bus->xvel = 0;
				ctx.anims[ANIM_CAR_WHEELS].running = false;
				ctx.anims[ANIM_CAR_WHEELS].frame = 0;
				start_animation(ANIM_BUS_DOOR_FRONT);
				ctx.sequence_delay = SECS_3;
				ctx.sequence_step++;
			}
			break;

		case 124:
			//Screen wipes to black
			ctx.wipe_out = true;
			ctx.sequence_delay = SECS_1;
			ctx.sequence_step++;
			break;

		case 125:
			ctx.sequence_step = SEQ_FINISHED;
			break;
	}
}

